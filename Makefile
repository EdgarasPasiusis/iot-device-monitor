CC = gcc

CFLAGS = -Wall -Wextra -Werror
LDLIBS = -lcjson -lmosquitto

TARGET = iot_monitor

SOURCES = src/main.c \
          src/device.c \
          src/telemetry.c \
          src/mqtt_client.c

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(SOURCES)
	$(CC) $(CFLAGS) $(SOURCES) $(LDLIBS) -o $(TARGET)

clean:
	rm -f $(TARGET)