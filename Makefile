
CC=gcc
CFLAGS=-Wall -Wextra -std=c11 -D_GNU_SOURCE
TARGET=canctl
SRC=main.c

all: $(TARGET)

$(TARGET):$(SRC)
	$(CC) $(CFLAGS) -o $(TARGET) $(SRC)

clean:
	rm -f $(TARGET)