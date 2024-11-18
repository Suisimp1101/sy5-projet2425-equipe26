CC = gcc
CFLAGS = -g -Wall -Wextra

compile : main.c
	$(CC) $(CFLAGS) -c main.c

clean : rm -f prog *.o