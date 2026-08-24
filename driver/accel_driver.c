#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/miscdevice.h>
#include <linux/fs.h>
#include <linux/uaccess.h>
#include <linux/mutex.h>
#include <linux/wait.h>
#include <linux/sched.h>
#include "accel_ioctl.h"

// Job state shared between client and daemon, protected by job_lock
static u32  job_data_in;
static u32  job_data_out;
static bool job_pending;    // true = client submitted, daemon hasn't picked it up
static bool job_running;    // true = daemon picked it up, working on it
static bool job_done;       // true = daemon finished, result ready for client

static DEFINE_MUTEX(job_lock);
static DECLARE_WAIT_QUEUE_HEAD(daemon_wq); // daemon sleeps here until a job arrives
static DECLARE_WAIT_QUEUE_HEAD(client_wq); // client sleeps here until result is ready

static int accel_open(struct inode *inode, struct file *file) {
    return 0;
}

static int accel_release(struct inode *inode, struct file *file) {
    return 0;
}

// Daemon (accel_sim) calls read() and blocks here until a job is submitted
static ssize_t accel_read(struct file *file, char __user *buf, size_t len, loff_t *off) {
    u32 val;

    if (len < sizeof(u32))
        return -EINVAL;

    // Sleep until job_pending becomes true, then wake up
    if (wait_event_interruptible(daemon_wq, job_pending))
        return -ERESTARTSYS;

    mutex_lock(&job_lock);
    val = job_data_in;
    job_pending = false;
    job_running = true;
    mutex_unlock(&job_lock);

    if (copy_to_user(buf, &val, sizeof(u32)))
        return -EFAULT;

    return sizeof(u32);
}

// Daemon calls write() to hand back the computed result
static ssize_t accel_write(struct file *file, const char __user *buf, size_t len, loff_t *off) {
    u32 val;

    if (len < sizeof(u32))
        return -EINVAL;

    if (copy_from_user(&val, buf, sizeof(u32)))
        return -EFAULT;

    mutex_lock(&job_lock);
    job_data_out = val;
    job_running = false;
    job_done = true;
    mutex_unlock(&job_lock);

    wake_up_interruptible(&client_wq); // wake the client waiting in ACCEL_IOC_WAIT
    return sizeof(u32);
}

static long accel_ioctl(struct file *file, unsigned int cmd, unsigned long arg) {
    u32 val;

    switch (cmd) {
    case ACCEL_IOC_SUBMIT:
        if (copy_from_user(&val, (u32 __user *)arg, sizeof(u32)))
            return -EFAULT;

        mutex_lock(&job_lock);
        job_data_in = val;
        job_pending = true;
        job_done    = false;
        mutex_unlock(&job_lock);

        wake_up_interruptible(&daemon_wq); // wake the daemon waiting in read()
        return 0;

    case ACCEL_IOC_WAIT:
        if (wait_event_interruptible(client_wq, job_done))
            return -ERESTARTSYS;

        mutex_lock(&job_lock);
        val = job_data_out;
        mutex_unlock(&job_lock);

        if (copy_to_user((u32 __user *)arg, &val, sizeof(u32)))
            return -EFAULT;
        return 0;

    default:
        return -ENOTTY;
    }
}

static const struct file_operations accel_fops = {
    .owner          = THIS_MODULE,
    .open           = accel_open,
    .release        = accel_release,
    .read           = accel_read,
    .write          = accel_write,
    .unlocked_ioctl = accel_ioctl,
};

static struct miscdevice accel_miscdev = {
    .minor = MISC_DYNAMIC_MINOR,
    .name  = "accel0",
    .fops  = &accel_fops,
};

static int __init accel_init(void) {
    int ret = misc_register(&accel_miscdev);
    if (ret)
        return ret;

    printk(KERN_INFO "accel_driver: loaded, /dev/accel0 ready\n");
    return 0;
}

static void __exit accel_exit(void) {
    misc_deregister(&accel_miscdev);
    printk(KERN_INFO "accel_driver: unloaded\n");
}

module_init(accel_init);
module_exit(accel_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("ipmdiabod");
MODULE_DESCRIPTION("Kernel/userspace daemon-split driver for simulated hardware accelerator");
