# Usage: make test | make simulate     (on Windows with WinLibs: mingw32-make test)
CC      ?= gcc
CFLAGS  ?= -std=c11 -Wall -Wextra -Wpedantic -g
INCLUDE  = -Iinclude

SRC   = src/ring_buffer.c src/crc16.c src/packet.c src/filter.c src/telemetry.c src/flight_fsm.c
TESTS = tests/test_main.c tests/test_ring_buffer.c tests/test_crc16.c tests/test_packet.c \
        tests/test_filter.c tests/test_telemetry.c tests/test_flight_fsm.c

run_tests: $(SRC) $(TESTS) $(wildcard include/*.h) $(wildcard tests/*.h)
	$(CC) $(CFLAGS) $(INCLUDE) $(SRC) $(TESTS) -o run_tests

simulate: $(SRC) app/simulate.c $(wildcard include/*.h)
	$(CC) $(CFLAGS) $(INCLUDE) $(SRC) app/simulate.c -o simulate

test: run_tests
	./run_tests

clean:
	rm -f run_tests run_tests.exe simulate simulate.exe

.PHONY: test clean
