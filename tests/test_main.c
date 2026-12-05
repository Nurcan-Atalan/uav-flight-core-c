#include "test_framework.h"

int tests_checks = 0;
int tests_failed = 0;

int main(void)
{
    printf("ring buffer\n");
    run_ring_buffer_tests();
    printf("crc16\n");
    run_crc16_tests();
    printf("packet framing\n");
    run_packet_tests();
    printf("sensor filters\n");
    run_filter_tests();
    printf("telemetry payload\n");
    run_telemetry_tests();
    printf("flight state machine\n");
    run_flight_fsm_tests();

    printf("\n%d checks, %d failed\n", tests_checks, tests_failed);
    if (tests_failed == 0) {
        printf("ALL TESTS PASSED\n");
        return 0;
    }
    return 1;
}
