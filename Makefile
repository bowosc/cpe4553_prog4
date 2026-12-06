CC = gcc
CFLAGS = -Wall

# TinyFS demo: driver + TinyFS interface + disk emulator
tinyFSDemo: tinyFSDemo.c libTinyFS.c blockdriver.c tinyFS.h tinyFS_errno.h blockdriver.h build_dir
	$(CC) $(CFLAGS) tinyFSDemo.c libTinyFS.c blockdriver.c -o build/tinyFSDemo

# Standalone disk-emulator test (Phase I)
prog4: main.c blockdriver.c blockdriver.h build_dir
	$(CC) $(CFLAGS) main.c blockdriver.c -o build/prog

build_dir:
	mkdir -p build

clean:
	rm -rf build
