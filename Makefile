CC      ?= cc
CFLAGS  ?= -O2 -Wall -Wextra

sweep: sweep.c
	$(CC) $(CFLAGS) -o $@ $< -lm

run: sweep
	./sweep

frame: sweep
	./sweep 1

clean:
	rm -f sweep

.PHONY: run frame clean
