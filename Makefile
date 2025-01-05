OUT = fsh
CC = gcc
CFLAGS = -g -Wall -Wextra

all: clean $(OUT)

run: $(OUT)
	./$(OUT)

$(OUT): src/codes/main.c
	$(CC) $(CFLAGS) -I./src/headers src/codes/*.c -o $(OUT) -lreadline

clean:
	rm -f fsh *.o