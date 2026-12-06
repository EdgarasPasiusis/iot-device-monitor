#ifndef MQTT_CLIENT_H
#define MQTT_CLIENT_H
#include <stdio.h>

#include "device.h"

struct mosquitto;

typedef struct
{
    struct mosquitto *mosq;
    DeviceStore *store;
    FILE *log_file;
} MqttClient;

int mqtt_client_start(MqttClient *client, DeviceStore *store, const char *host, int port, FILE *log_file);
void mqtt_client_stop(MqttClient *client);

#endif