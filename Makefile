CC = gcc
CFLAGS = -Wall

prog4: main.c blockdriver.c blockdriver.h build_dir
	$(CC) $(CFLAGS) main.c blockdriver.c -o build/prog

build_dir:
	mkdir -p build

clean:
	rm -f build
