CC = gcc
CFLAGS = -Wall -Isrc/ui -Isrc/app
LDFLAGS = -lpynq

TARGET = heartbeat_app
SRCS = src/main.c src/app/functions.c

all:
	$(CC) $(SRCS) $(CFLAGS) -o $(TARGET) $(LDFLAGS)

clean:
	rm -f $(TARGET)