CC = cc
CFLAGS = -Wall -Wextra -g

TARGET = build/main
SRC = src/main.c

$(TARGET): $(SRC) src/hashtable.c
	mkdir -p build
	$(CC) $(CFLAGS) $(SRC) -o $(TARGET)

clean:
	rm -rf build/*
