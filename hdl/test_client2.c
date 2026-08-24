#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <stdint.h>
#include "accel_ioctl.h"

int main() {
    int fd = open("/dev/accel0", O_RDWR);
    if (fd < 0) { perror("open"); return 1; }

    uint32_t data_in = 0x04030201;
    uint32_t result = 0;

    printf("Submitting job: data_in=0x%08x\n", data_in);

    if (ioctl(fd, ACCEL_IOC_SUBMIT, &data_in) < 0) {
        perror("ioctl SUBMIT");
        return 1;
    }

    printf("Waiting for result...\n");

    if (ioctl(fd, ACCEL_IOC_WAIT, &result) < 0) {
        perror("ioctl WAIT");
        return 1;
    }

    printf("Result: 0x%08x\n", result);

    close(fd);
    return 0;
}
