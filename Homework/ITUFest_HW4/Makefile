CFLAGS = -std=c11 -Wall -Wextra -pedantic
SRC = fest.c

fest: $(SRC)
	$(CC) $(CFLAGS) $(SRC) -o fest

check:
	$(CC) $(CFLAGS) -DSOURCE='"$(abspath $(SRC))"' tests/unit.c -o unit
	./unit
	$(CC) $(CFLAGS) $(SRC) -o fest
	sh tests/check.sh
	@sh tests/encore.sh

clean:
	rm -f fest unit

.PHONY: check clean
