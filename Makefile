
CC=gcc
CFLAGS=-Wall -Wextra -std=c11
TARGET=canctl
SRC=main.c

all: $(TARGET)

$(TARGET):m$(SRC)
	$(CC) $(CFLAGS) -o $(TARGET) $(SRC)

clean:
	rm -f $(TARGET)