CFLAGS = -std=c99 -W -Wall -O3
# CFLAGS += -g -fsanitize=address

.PHONY: test clean

test: orleis
	./orleis e < orleis | ./orleis d | diff -q -s - orleis

clean:
	rm -f orleis

