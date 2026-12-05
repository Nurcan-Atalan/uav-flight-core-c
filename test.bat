@echo off
rem Builds and runs all unit tests (Windows, needs gcc on PATH).
gcc -std=c11 -Wall -Wextra -Wpedantic -Iinclude src\ring_buffer.c src\crc16.c src\packet.c src\filter.c src\telemetry.c src\flight_fsm.c tests\test_main.c tests\test_ring_buffer.c tests\test_crc16.c tests\test_packet.c tests\test_filter.c tests\test_telemetry.c tests\test_flight_fsm.c -o run_tests.exe
if errorlevel 1 exit /b 1
run_tests.exe
