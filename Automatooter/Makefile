# Compiler and flags
CC = gcc
CFLAGS = -Wall -std=c99 -O1 -I/usr/local/include
LDFLAGS = -L/usr/local/lib -lraylib -lGL -lm -lpthread -ldl -lrt -lX11

# Target executable name and source files
TARGET = game
SRC = $(wildcard *.c)
HEADERS = $(wildcard *.h)

all: $(TARGET)

$(TARGET): $(SRC) $(HEADERS)
	$(CC) $(SRC) -o $(TARGET) $(CFLAGS) $(LDFLAGS)

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(TARGET)
