CC      = gcc
CFLAGS  = -std=c99 -Wall -Wextra -O2 -Isim -Isrc
SRC     = sim/rescue_sim.c src/check.c src/map.c src/rescue1.c src/rescue2.c src/rescue3.c src/main.c
HDR     = sim/rescue_sim.h src/rescue.h
CMD    ?= check
MAP    ?= missions/s1_8x8.txt
STAGE  ?=
# command:scenario pairs, compared with tests/expected/<command>/<scenario>_8x8.txt
TESTS   = check:s1 check:s2 check:s3 check:s4 \
          map:s1 map:s2 map:s3 map:s4 \
          rescue1:s1 rescue1:s2 \
          rescue2:s1 rescue2:s2 rescue2:s3 \
          rescue3:s4

.PHONY: all run check asan clean

all: rescue

rescue: $(SRC) $(HDR)
	$(CC) $(CFLAGS) $(SRC) -o $@

# make run CMD=map MAP=missions/s2_8x8.txt
run: rescue
	./rescue $(CMD) $(MAP)

# compares your output on the 8x8 scenarios with tests/expected/
# make check STAGE=map   runs only the tests of one command
check: rescue
	@pass=0; total=0; \
	for t in $(TESTS); do \
	  cmd=$${t%%:*}; map=$${t##*:}_8x8; \
	  if [ -n "$(STAGE)" ] && [ "$$cmd" != "$(STAGE)" ]; then continue; fi; \
	  mkdir -p tests/out/$$cmd; \
	  ./rescue $$cmd missions/$$map.txt > tests/out/$$cmd/$$map.txt 2>&1; \
	  total=$$((total+1)); \
	  if diff -q tests/expected/$$cmd/$$map.txt tests/out/$$cmd/$$map.txt > /dev/null; then \
	    echo "PASS  $$cmd $$map"; pass=$$((pass+1)); \
	  else \
	    echo "FAIL  $$cmd $$map   (diff tests/expected/$$cmd/$$map.txt tests/out/$$cmd/$$map.txt)"; \
	  fi; \
	done; \
	echo "$$pass / $$total passed"

# memory checker: make asan && ./rescue_asan rescue3 missions/s4_40x40.txt
asan: $(SRC) $(HDR)
	$(CC) -std=c99 -Wall -Wextra -g -fsanitize=address,undefined -Isim -Isrc $(SRC) -o rescue_asan

clean:
	rm -f rescue rescue_asan
	rm -rf tests/out rescue_asan.dSYM
