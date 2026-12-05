@echo off
rem Builds and runs the flight simulation. Usage: simulate.bat [normal ^| lowbattery ^| linkloss]
gcc -std=c11 -Wall -Wextra -Wpedantic -Iinclude src\ring_buffer.c src\crc16.c src\packet.c src\filter.c src\telemetry.c src\flight_fsm.c app\simulate.c -o simulate.exe
if errorlevel 1 exit /b 1
simulate.exe %*
