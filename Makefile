# Makefile - Projet Parking Simulator
# ESIEA 2024-2025

CC = gcc
CFLAGS = -Wall -Wextra -g -D_DEFAULT_SOURCE
LIBS = -lSDL2 -lSDL2_ttf -lSDL2_mixer -lSDL2_image -lm

SRCS = main.c map.c logic.c sound.c
OBJS = $(SRCS:.c=.o)
TARGET = parking_sim

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) -o $@ $^ $(LIBS)

%.o: %.c
	$(CC) -o $@ -c $< $(CFLAGS)

clean:
	rm -f $(OBJS) $(TARGET)

run: $(TARGET)
	./$(TARGET)

.PHONY: all clean run
