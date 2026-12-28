CC = gcc
CFLAGS = -std=c99 -O2 -Wall -Wextra -Iinclude
LDFLAGS = -lm

SRCS = src/main.c src/io_utils.c src/physics.c src/solver.c src/profiles.c src/ui.c
OBJS = $(SRCS:.c=.o)

ifeq ($(OS),Windows_NT)
    TARGET = ruzgar_gulu.exe
else
    TARGET = ruzgar_gulu
endif

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(OBJS) -o $(TARGET) $(LDFLAGS)

src/%.o: src/%.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET)
