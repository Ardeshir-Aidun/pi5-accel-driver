#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <time.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include "accel_ioctl.h"

// Plain CPU CRC-32 (same polynomial as your hardware model)
static uint32_t cpu_crc32(uint32_t data_in) {
    uint32_t crc = 0xFFFFFFFF;
    uint8_t bytes[4] = {
        (uint8_t)(data_in & 0xFF),
        (uint8_t)((data_in >> 8) & 0xFF),
        (uint8_t)((data_in >> 16) & 0xFF),
        (uint8_t)((data_in >> 24) & 0xFF)
    };
    for (int b = 0; b < 4; b++) {
        crc ^= bytes[b];
        for (int i = 0; i < 8; i++) {
            if (crc & 1) crc = (crc >> 1) ^ 0xEDB88320;
            else crc = crc >> 1;
        }
    }
    return crc ^ 0xFFFFFFFF;
}

static double now_ms() {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec * 1000.0 + ts.tv_nsec / 1e6;
}

int main() {
    int fd = open("/dev/accel0", O_RDWR);
    if (fd < 0) { perror("open"); return 1; }

    int counts[] = {10, 50, 100, 500};
    int num_counts = sizeof(counts) / sizeof(counts[0]);

    printf("jobs,cpu_ms,accel_ms\n");

    for (int c = 0; c < num_counts; c++) {
        int n = counts[c];

        double t0 = now_ms();
        for (int i = 0; i < n; i++) {
            volatile uint32_t r = cpu_crc32((uint32_t)i);
            (void)r;
        }
        double t1 = now_ms();
        double cpu_ms = t1 - t0;

        double t2 = now_ms();
        for (int i = 0; i < n; i++) {
            uint32_t data_in = (uint32_t)i;
            uint32_t result = 0;
            ioctl(fd, ACCEL_IOC_SUBMIT, &data_in);
            ioctl(fd, ACCEL_IOC_WAIT, &result);
        }
        double t3 = now_ms();
        double accel_ms = t3 - t2;

        printf("%d,%.3f,%.3f\n", n, cpu_ms, accel_ms);
    }

    close(fd);
    return 0;
}
