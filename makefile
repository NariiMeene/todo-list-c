CC = gcc
CFLAGS = -Wall -Wextra -Wpedantic -Wshadow -std=c11
SOURCES = main.c taches.c ui.c calendrier.c
HEADERS = taches.h ui.h calendrier.h

ifeq ($(OS),Windows_NT)
    LIBS = -lraylib -lopengl32 -lgdi32 -lwinmm
    CIBLE = todo.exe
else ifeq ($(shell uname),Darwin)
    LIBS = -lraylib -framework OpenGL -framework Cocoa -framework IOKit -framework CoreVideo
    CIBLE = todo
else
    LIBS = -lraylib -lGL -lm -lpthread -ldl -lrt -lX11
    CIBLE = todo
endif

$(CIBLE): $(SOURCES) $(HEADERS)
	$(CC) $(CFLAGS) $(SOURCES) -o $(CIBLE) $(LIBS)

clean:
	rm -f todo todo.exe taches.txt

.PHONY: clean
