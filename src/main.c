
#include <stdio.h>
#include <signal.h>
#include <unistd.h>
#include <stdlib.h>
#include <getopt.h>

#include "device.h"
#include "mqtt_client.h"

static volatile sig_atomic_t running = 1;

void handle_sigint(int signal_number)
{
    (void)signal_number;
    running = 0;
}

void print_help(const char *program_name)
{
    printf("Usage: %s [OPTIONS]\n", program_name);
    printf("Options:\n");
    printf("  -H HOST    MQTT broker address (default: localhost)\n");
    printf("  -P PORT    MQTT broker port (default: 1883)\n");
    printf("  -o FILE    Save telemetry and alerts to a log file\n");
    printf("  -h         Display this help message\n");
}

int main(int argc, char *argv[])
{
    DeviceStore store = {0};
    MqttClient client = {0};

    const char *host = "localhost";
    int port = 1883;
    const char *log_path = NULL;
    FILE *log_file = NULL;

    int option;

    while ((option = getopt(argc, argv, "H:P:o:h")) != -1)
    {
        switch (option)
        {
        case 'o':
            log_path = optarg;
            break;

        case 'H':
            host = optarg;
            break;

        case 'P':
        {
            char *endptr;
            long parsed_port = strtol(optarg, &endptr, 10);

            if (endptr == optarg ||
                *endptr != '\0' ||
                parsed_port < 1 ||
                parsed_port > 65535)
            {
                printf("Invalid MQTT port!\n");
                return 1;
            }

            port = (int)parsed_port;
            break;
        }

        case 'h':
            print_help(argv[0]);
            return 0;

        default:
            print_help(argv[0]);
            return 1;
        }
    }

    if (log_path != NULL)
    {
        log_file = fopen(log_path, "a");

        if (log_file == NULL)
        {
            perror("Failed to open log file");
            return 1;
        }
        printf("Logging to file: %s\n", log_path);
    }

    signal(SIGINT, handle_sigint);

    printf("Starting IoT Device Monitor...\n");
    printf("MQTT Broker: %s:%d\n", host, port);

    if (!mqtt_client_start(&client, &store, host, port, log_file))
    {
        printf("Failed to start MQTT client!\n");

        if (log_file != NULL)
        {
            fclose(log_file);
        }
        return 1;
    }

    printf("IoT Device Monitor is running!\n");
    printf("Press Ctrl+C to stop.\n");

    while (running)
    {
        sleep(1);
    }

    printf("\nShutdown signal received!\n");

    mqtt_client_stop(&client);

    if (log_file != NULL)
    {
        fclose(log_file);
        printf("Log file closed.\n");
    }

    printf("IoT Device Monitor stopped.\n");

    return 0;
}
