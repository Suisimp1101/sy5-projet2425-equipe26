OUT = fsh
CC = gcc
CFLAGS = -g -Wall -Wextra

all: $(OUT)

run: $(OUT)
	./$(OUT)

$(OUT): src/main.c
	$(CC) $(CFLAGS) src/main.c -o $(OUT) -lreadline

clean:
	rm -f fsh *.o