CC = gcc
CFLAGS = -Wall
LDLIBS = -lcrypto

# TinyFS demo: driver + TinyFS interface + disk emulator
tinyFSDemo: tinyFSDemo.c libTinyFS.c blockdriver.c tinyFS.h tinyFS_errno.h blockdriver.h build_dir
	$(CC) $(CFLAGS) tinyFSDemo.c libTinyFS.c blockdriver.c -o build/tinyFSDemo $(LDLIBS)

build_dir:
	mkdir -p build

clean:
	rm -rf build
