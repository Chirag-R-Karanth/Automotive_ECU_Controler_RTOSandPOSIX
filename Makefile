CFLAGS = -std=c11 -O2 -Wall -Wextra -Wpedantic -Werror -Isrc
ecu: src/main.c src/ecu.c src/ecu.h
	$(CC) $(CFLAGS) -pthread src/main.c src/ecu.c -o $@
test-ecu: tests/test.c src/ecu.c src/ecu.h
	$(CC) $(CFLAGS) tests/test.c src/ecu.c -o $@
.PHONY: test clean
test: ecu test-ecu
	./test-ecu
	./ecu demo > demo.csv
	awk -F, -f tests/check.awk demo.csv
clean:
	$(RM) ecu test-ecu demo.csv

include $(wildcard labs/*.mk)
