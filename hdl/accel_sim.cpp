#include <cstdio>
#include <cstdint>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include "accel_ioctl.h"
#include "obj_dir_sim/Vcrc32.h"
#include "verilated.h"

// Runs the CRC-32 hardware model for one 32-bit input word, returns the result
static uint32_t run_crc32(Vcrc32* dut, uint32_t data_in) {
    dut->rst_n = 0;
    dut->clk = 0;
    dut->start = 0;
    dut->data_in = 0;
    for (int i = 0; i < 4; i++) { dut->clk = !dut->clk; dut->eval(); }
    dut->rst_n = 1;

    dut->data_in = data_in;
    dut->start = 1;
    dut->done = 0;

    while (!dut->done) {
        dut->clk = !dut->clk; dut->eval();
        dut->clk = !dut->clk; dut->eval();
        if (dut->clk == 0) dut->start = 0;
    }

    return dut->data_out;
}

int main(int argc, char** argv) {
    Verilated::commandArgs(argc, argv);

    int fd = open("/dev/accel0", O_RDWR);
    if (fd < 0) { perror("open /dev/accel0"); return 1; }

    Vcrc32* dut = new Vcrc32;

    printf("accel_sim (daemon): waiting for jobs from /dev/accel0...\n");

    while (true) {
        uint32_t data_in = 0;

        // Blocks here until the kernel driver has a job for us
        ssize_t n = read(fd, &data_in, sizeof(data_in));
        if (n != sizeof(data_in)) {
            perror("read");
            continue;
        }

        printf("accel_sim: job received, data_in=0x%08x\n", data_in);

        uint32_t result = run_crc32(dut, data_in);

        printf("accel_sim: computed result=0x%08x, sending back\n", result);

        ssize_t w = write(fd, &result, sizeof(result));
        if (w != sizeof(result)) {
            perror("write");
        }
    }

    close(fd);
    return 0;
}
