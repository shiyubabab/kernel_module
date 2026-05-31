/*************************************************************************
	> File Name: hello_driver.c
	> Author: mlxh
	> Mail: mlxh_gto@163.com 
	> Created Time: Sun 31 May 2026 01:24:39 PM CST
 ************************************************************************/


//include for linux module
#include <linux/init.h>
#include <linux/module.h>
#include <linux/kernel.h>

//include for char device
#include <linux/fs.h> // register number of device
#include <linux/cdev.h> // struct for cdev
#include <linux/device.h> // class_create,device_create
#include <linux/uaccess.h> // copy_to_user and copy_from user

MODULE_LICENSE("GPL");
MODULE_AUTHOR("mlxh");
MODULE_DESCRIPTION("My First Arch Linux Zen Kernel Module");
MODULE_VERSION("1.0");

#define DEVICE_NAME "mlxh_cool_dev"
#define CLASS_NAME "cool_dev_class"
#define BUF_SIZE 256

#ifndef MLXH_INFO
#define MLXH_INFO(fmt,...) pr_info("MLXH INFO:"fmt"\n",##__VA_ARGS__)
#define MLXH_ERROR(fmt,...) pr_err("MLXH ERROR:"fmt"\n",##__VA_ARGS__)
#endif

static dev_t dev_num; // the number of dev
static struct cdev my_cdev; // char device struct
static struct class *my_class = NULL; // class of device
static struct device *my_device = NULL; // point of device
static char kernel_buffer[BUF_SIZE];

//--- application api ---

static int dev_open(struct inode *inodep, struct file *filep)
{
	MLXH_INFO("Device opend by application.");
	return 0;
}

static ssize_t dev_read(struct file *filep, char __user *buffer, size_t len, loff_t *offset)
{
	size_t bytes_to_copy;

	if(*offset >= BUF_SIZE) return 0;

	bytes_to_copy = (len < BUF_SIZE - *offset) ? len:(BUF_SIZE - *offset);
	if(bytes_to_copy == 0) return 0;

	if(copy_to_user(buffer,kernel_buffer + *offset,bytes_to_copy)){
		return -EFAULT;
	}

	*offset += bytes_to_copy;
	MLXH_INFO("Read %zux bytes from device.",bytes_to_copy);
	return bytes_to_copy;
}

static ssize_t dev_write(struct file *filep, const char __user *buffer, size_t len, loff_t *offset)
{
	size_t bytes_to_copy;
	bytes_to_copy = (len<BUF_SIZE) ? len : BUF_SIZE;

	memset(kernel_buffer,0,BUF_SIZE);
	if(copy_from_user(kernel_buffer,buffer,bytes_to_copy)){
		return -EFAULT;
	}

	MLXH_INFO("Received from app: %s",kernel_buffer);
	return bytes_to_copy;
}

static int dev_release(struct inode *inodep, struct file *filep)
{
	MLXH_INFO("Device successfully closed.");
	return 0;
}

static struct file_operations fops = {
	.owner = THIS_MODULE,
	.open = dev_open,
	.read = dev_read,
	.write = dev_write,
	.release = dev_release,
};

static int __init hello_init(void)
{
	int ret;

	ret = alloc_chrdev_region(&dev_num,0,1,DEVICE_NAME);
	if(ret < 0){
		MLXH_ERROR("Failed to allocate device number");
		return ret;
	}
	MLXH_INFO("Allocated Major = %d, Minor = %d",MAJOR(dev_num),MINOR(dev_num));

	cdev_init(&my_cdev, &fops);
	ret = cdev_add(&my_cdev, dev_num, 1);
	if(ret < 0){
		unregister_chrdev_region(dev_num, 1);
		MLXH_ERROR("Failed to add cdev");
		return ret;
	}

	my_class = class_create(CLASS_NAME);
	if(IS_ERR(my_class)){
		cdev_del(&my_cdev);
		unregister_chrdev_region(dev_num, 1);
		MLXH_ERROR("Failed to create class");
		return PTR_ERR(my_class);
	}

	my_device = device_create(my_class,NULL,dev_num,NULL,DEVICE_NAME);
	if(IS_ERR(my_device)){
		class_destroy(my_class);
		cdev_del(&my_cdev);
		unregister_chrdev_region(dev_num, 1);
		MLXH_ERROR("Failed to create device");
		return PTR_ERR(my_device);
	}

	strcpy(kernel_buffer, "Hello from Kernel Space!");
	
	MLXH_INFO("==========================================================");
	MLXH_INFO("Hello, Arch Linux Zen! Your driver is loaded successfully.");
	MLXH_INFO("==========================================================");

	return ret;
}


static void __exit hello_exit(void)
{
	device_destroy(my_class,dev_num);
	class_destroy(my_class);
	cdev_del(&my_cdev);
	unregister_chrdev_region(dev_num, 1);

	MLXH_INFO("========================================");
	MLXH_INFO("Goodbye! Driver removed from Zen Kernel.");
	MLXH_INFO("========================================");
}

module_init(hello_init);
module_exit(hello_exit);
