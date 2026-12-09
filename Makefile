CC = gcc
CFLAGS = -O3 -march=native -fopenmp -Wall -Wextra -std=gnu11
LDFLAGS = -fopenmp
TARGET = tri
OBJS = main.o graph.o triangles.o

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(LDFLAGS) -o $@ $^

%.o: %.c graph.h
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(TARGET) $(OBJS)

.PHONY: all clean
