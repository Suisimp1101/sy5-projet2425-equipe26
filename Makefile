OUT = fsh
CC = gcc
CFLAGS = -g -Wall -Wextra

all: $(OUT)
	./$(OUT)

$(OUT): src/main.c
	$(CC) $(CFLAGS) src/main.c -o $(OUT)

clean:
	rm -f fsh *.o