# CRC-32 Hardware Accelerator on Raspberry Pi 5

This project builds a small hardware accelerator that computes CRC-32 checksums, and connects it to a Linux kernel driver running on a Raspberry Pi 5. I did not have access to a physical FPGA, so instead of running the hardware design on real chip hardware, I simulated it in software using a tool called Verilator. It let me compile a hardware design into a program that behaves exactly like the real chip would. This is actually a real technique used by chip and driver teams, since it lets you test and build software against hardware that does not exist yet.

## What CRC-32 is

CRC-32 is a simple checksum algorithm used to detect errors in data. It takes some input data and produces a 32 bit number that acts like a fingerprint of that data. It is widely used in things like Ethernet networking, ZIP files, and PNG images. I picked it for this project because it is simple enough to fully understand and verify, but still a real, recognized algorithm rather than something made up.

## How the pieces fit together

There are three main pieces.

The first piece is the hardware design itself, written in SystemVerilog, in the file crc32.sv. This is a state machine that takes in a 32 bit number, processes it one byte at a time, and produces the CRC-32 result. I wrote a separate testbench file, crc32_tb.sv, to test this design in simulation before touching anything else, and I checked its output against Python's built in CRC-32 function to make sure the logic was actually correct and not just running without errors. Both gave the same result, 0xb63cfbcd, so I knew the hardware design itself was correct before building anything on top of it.

The second piece is a program called accel_sim, which acts like the actual hardware chip would. It loads the same CRC-32 design, but instead of running on real silicon, it runs as a compiled Verilator model inside a normal Linux program. This program waits for a job to be sent to it, computes the CRC-32 result using the hardware model, and sends the answer back.

The third piece is a real Linux kernel driver, accel_driver.c, which I wrote and loaded into the Pi's kernel. This driver acts as the middleman between a client program and accel_sim. When a client program wants a CRC-32 computed, it sends a request to the driver. The driver wakes up accel_sim, which does the computation, and the driver then passes the result back to the client. I used a lock, called a mutex, to make sure only one program touches the shared data at a time, and I used something called a wait queue so that both the client and the daemon can sleep and wait efficiently instead of constantly checking in a loop wasting CPU time.

I wrote a small test program, test_client2.c, to prove this entire pipeline works from end to end, and it produced the same correct CRC-32 result as the original simulation, confirming the whole system works correctly together.

## Why I split it this way

Early on, I built a simpler version where the daemon and the driver both read and wrote to a shared block of memory directly. I changed this to route everything through the kernel driver instead, using proper commands and blocking calls, because this is closer to how real drivers are built in practice. Many real hardware driver stacks, including AMD's GPU drivers, split work this way, with a small piece living inside the kernel and the more complex logic living in a separate userspace program. This way, if the userspace program crashes, it does not take down the whole operating system, which is one of the reasons real systems are built this way.

## Performance results

I benchmarked the accelerator pipeline against just running CRC-32 directly on the Pi's CPU, at different numbers of jobs.

With 10 jobs, plain CPU took 0.004 milliseconds, and the full accelerator pipeline took 0.322 milliseconds.

With 50 jobs, CPU took 0.020 milliseconds, and the pipeline took 1.273 milliseconds.

With 100 jobs, CPU took 0.041 milliseconds, and the pipeline took 2.412 milliseconds.

With 500 jobs, CPU took 0.208 milliseconds, and the pipeline took 12.288 milliseconds.

The accelerator pipeline is slower than the CPU in every case, and that is expected. This is a simulated accelerator, not real hardware, so every job has to go through a system call, wake up a sleeping program, run a software model, and pass the result back through the kernel. A real chip would not have this overhead. The point of this project was not to be fast. It was to build and verify a complete, working pipeline between a kernel driver and a piece of hardware, the same kind of work that happens on real chip teams before physical chips exist to test against.

## What I would build next

Given more time, I would connect this to a real FPGA over SPI or PCIe instead of a simulated model, which would let me measure real hardware timing instead of simulated timing.

## Requirements

Raspberry Pi 5, Raspberry Pi OS 64 bit, Verilator, and Linux kernel headers matching the currently running kernel.
