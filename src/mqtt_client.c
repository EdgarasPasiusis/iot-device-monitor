#include "mqtt_client.h"
#include <stdio.h>
#include <mosquitto.h>
#include <stdbool.h>
#include "telemetry.h"
#include <stdlib.h>
#include <string.h>
#include <cjson/cJSON.h>

void mqtt_publish_alert(
    MqttClient *client,
    const Device *device,
    const char *alert,
    double value)
{
    if (client == NULL || client->mosq == NULL ||
        device == NULL || alert == NULL)
    {
        return;
    }

    char topic[DEVICE_ID_LENGTH + 32];

    snprintf(
        topic,
        sizeof(topic),
        "iot/devices/%s/alert",
        device->id);

    cJSON *root = cJSON_CreateObject();

    if (root == NULL)
    {
        printf("Failed to create alert JSON!\n");
        return;
    }

    cJSON_AddStringToObject(root, "device_id", device->id);
    cJSON_AddStringToObject(root, "alert", alert);
    cJSON_AddNumberToObject(root, "value", value);
    cJSON_AddNumberToObject(root, "timestamp", (double)device->timestamp);

    char *payload = cJSON_PrintUnformatted(root);

    if (payload == NULL)
    {
        printf("Failed to create alert payload!\n");
        cJSON_Delete(root);
        return;
    }

    int result = mosquitto_publish(
        client->mosq,
        NULL,
        topic,
        (int)strlen(payload),
        payload,
        0,
        false);

    if (result == MOSQ_ERR_SUCCESS)
    {
        printf("MQTT alert published: %s\n", alert);

        if (client->log_file != NULL)
        {
            fprintf(
                client->log_file,
                "MQTT alert published | Topic: %s | Payload: %s\n",
                topic,
                payload);

            fflush(client->log_file);
        }
    }
    else
    {
        printf("Failed to publish MQTT alert: %s\n",
               mosquitto_strerror(result));
    }

    free(payload);
    cJSON_Delete(root);
}

void on_message(
    struct mosquitto *mosq,
    void *userdata,
    const struct mosquitto_message *message)
{
    (void)mosq;

    MqttClient *client = userdata;

    if (client == NULL ||
        client->store == NULL ||
        message == NULL ||
        message->payload == NULL ||
        message->payloadlen <= 0)
    {
        return;
    }

    char *json = malloc((size_t)message->payloadlen + 1);

    if (json == NULL)
    {
        printf("Failed to allocate memory for MQTT message!\n");
        return;
    }

    memcpy(json, message->payload, (size_t)message->payloadlen);

    json[message->payloadlen] = '\0';

    printf("Received MQTT message!\n");
    printf("Topic: %s\n", message->topic);

    if (client->log_file != NULL)
    {
        fprintf(
            client->log_file,
            "Received telemetry | Topic: %s | Payload: %s\n",
            message->topic,
            json);

        fflush(client->log_file);
    }

    Device *device = telemetry_process(client->store, json);

    if (device != NULL)
    {
        printf("Telemetry processed succesfully!\n");
        telemetry_check_alerts(device);

        if (device->temperature > 30)
        {
            mqtt_publish_alert(
                client,
                device,
                "HIGH_TEMPERATURE",
                device->temperature);
        }

        if (device->humidity > 80)
        {
            mqtt_publish_alert(
                client,
                device,
                "HIGH_HUMIDITY",
                device->humidity);
        }

        if (device->battery < 20)
        {
            mqtt_publish_alert(
                client,
                device,
                "LOW_BATTERY",
                device->battery);
        }
    }

    free(json);
}

void on_connect(struct mosquitto *mosq, void *userdata, int result)
{
    (void)userdata;

    if (result != 0)
    {
        printf("Failed to connect to MQTT broker! Error: %d\n", result);
        return;
    }

    printf("Connected to MQTT broker successfully!\n");

    int subscribe_result = mosquitto_subscribe(
        mosq,
        NULL,
        "iot/devices/+/telemetry",
        0);

    if (subscribe_result != MOSQ_ERR_SUCCESS)
    {
        printf("Failed to subscribe to MQTT topic!\n");
        return;
    }
    printf("Subscription request sent succesfully!\n");
}

void on_disconnect(struct mosquitto *mosq, void *userdata, int result)
{
    (void)mosq;
    (void)userdata;

    if (result != 0)
    {
        printf("MQTT connection lost! Reconnecting...\n");
    }
    else
    {
        printf("Disconnected from MQTT broker.\n");
    }
}

int mqtt_client_start(MqttClient *client, DeviceStore *store, const char *host, int port, FILE *log_file)
{
    if (store == NULL || client == NULL || host == NULL || port < 1 || port > 65535)
    {
        printf("Invalid MQTT client or device store, host or port!\n");
        return 0;
    }

    client->store = store;
    client->log_file = log_file;
    client->mosq = NULL;
    printf("Starting MQTT client ...\n");

    int result = mosquitto_lib_init();

    if (result != MOSQ_ERR_SUCCESS)
    {
        printf("MQTT library initialization failed!\n");
        return 0;
    }
    printf("MQTT library initialized successfully!\n");

    client->mosq = mosquitto_new(
        "iot_device_monitor",
        true,
        client);

    if (client->mosq == NULL)
    {
        printf("Failed to create MQTT client!\n");
        mosquitto_lib_cleanup();
        return 0;
    }
    printf("MQTT client created successfully!\n");

    mosquitto_message_callback_set(client->mosq, on_message);
    mosquitto_connect_callback_set(client->mosq, on_connect);
    mosquitto_disconnect_callback_set(client->mosq, on_disconnect);

    result = mosquitto_reconnect_delay_set(client->mosq, 2, 3, true);

    if (result != MOSQ_ERR_SUCCESS)
    {
        printf("Failed to set MQTT reconnect delay!\n");
        mosquitto_destroy(client->mosq);
        client->mosq = NULL;
        mosquitto_lib_cleanup();
        return 0;
    }

    result = mosquitto_connect_async(client->mosq, host, port, 60);
    if (result != MOSQ_ERR_SUCCESS)
    {
        printf("Failed to initialize MQTT connection: %s\n",
               mosquitto_strerror(result));

        mosquitto_destroy(client->mosq);
        client->mosq = NULL;
        mosquitto_lib_cleanup();
        return 0;
    }

    result = mosquitto_loop_start(client->mosq);

    if (result != MOSQ_ERR_SUCCESS)
    {
        printf("Failed to start MQTT network loop!\n");
        mosquitto_destroy(client->mosq);
        client->mosq = NULL;
        mosquitto_lib_cleanup();
        return 0;
    }

    printf("MQTT network loop started successfully!\n");

    return 1;
}

void mqtt_client_stop(MqttClient *client)
{
    if (client == NULL || client->mosq == NULL)
    {
        return;
    }
    printf("Stopping MQTT client...\n");

    mosquitto_disconnect(client->mosq);
    mosquitto_loop_stop(client->mosq, false);
    mosquitto_destroy(client->mosq);
    client->mosq = NULL;
    mosquitto_lib_cleanup();
    printf("MQTT client stopped successfully!\n");
}