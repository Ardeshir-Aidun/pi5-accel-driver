#ifndef ACCEL_IOCTL_H
#define ACCEL_IOCTL_H

#ifdef __KERNEL__
#include <linux/ioctl.h>
#include <linux/types.h>
#else
#include <sys/ioctl.h>
#include <stdint.h>
typedef uint32_t __u32;
#endif

#define ACCEL_IOC_MAGIC   'a'
#define ACCEL_IOC_SUBMIT  _IOW(ACCEL_IOC_MAGIC, 1, __u32)  // client -> driver: submit data_in
#define ACCEL_IOC_WAIT    _IOR(ACCEL_IOC_MAGIC, 2, __u32)  // client <- driver: get result

#endif
