CC = gcc
CFLAGS = -Wall

prog4: main.c blockdriver.c blockdriver.h
	$(CC) $(CFLAGS) main.c blockdriver.c -o prog

clean:
	rm -f prog
