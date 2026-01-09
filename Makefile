CC = clang
CFLAGS = -Wall -Werror -g

default: main

main: main.c
	$(CC) $(CFLAGS) -o main main.c

clean:
	rm main
