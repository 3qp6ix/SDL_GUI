CC = gcc

SRC = main.c $(wildcard src/*.c)

INCLUDE = -IC:/Libraries/SDL2/include -I./include

LIBDIR = -LC:/Libraries/SDL2/lib

LIBS = -lmingw32 -lSDL2main -lSDL2

OUT = main.exe

all:
	$(CC) $(SRC) $(INCLUDE) $(LIBDIR) $(LIBS) -o $(OUT)