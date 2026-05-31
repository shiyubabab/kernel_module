/*************************************************************************
	> File Name: mlxh_mmap_driver.c
	> Author: mlxh
	> Mail: mlxh_gto@163.com 
	> Created Time: Sun 31 May 2026 06:07:16 PM CST
 ************************************************************************/

#include "../mlxh_helper.h"
#include <linux/mm.h>
#include <linux/vmalloc.h>

MODULE_LICENSE("GPL");
MODULE_AUTHOR("mlxh");
MODULE_DESCRIPTION("Zero-Copy mmap Virtual Driver");
MODULE_VERSION("1.0");

#define SHM_SIZE (4*1024)
static char *kernel_shm_buffer = NULL;

static int dev_mmap(struct file *filep, struct vm_area_struct *vma)
{
	unsigned long pfn; // Page Frame Number
	int ret;

	MLXH_INFO("mmap operation triggered by application!");

	pfn = vmalloc_to_pfn(kernel_shm_buffer);
	ret = remap_pfn_range(vma,vma->vm_start,pfn,vma->vm_end - vma->vm_start,vma->vm_page_prot);
	if(ret<0){
		MLXH_ERROR("Remap physical memory failed");
		return ret;
	}
	MLXH_INFO("Memory remapped successfully to User Space!");
	return 0;
}


static int dev_open(struct inode *inodep,struct file *filep)
{
	kernel_shm_buffer = vmalloc(SHM_SIZE);
	if(!kernel_shm_buffer) return -ENOMEM;
	memset(kernel_shm_buffer, 0 ,SHM_SIZE);

	strcpy(kernel_shm_buffer,"Initial magic token from Kernel Space!");
	return 0;
}

static int dev_release(struct inode *inodep,struct file *filep)
{
	if(kernel_shm_buffer) vfree(kernel_shm_buffer);
	return 0;
}

static struct file_operations fops = {
	.owner = THIS_MODULE,
	.open = dev_open,
	.release = dev_release,
	.mmap = dev_mmap,
};

MLXH_DEFINE_VIRTUAL_DEVICE("mlxh_mmap_dev","mlxh_mmap_class",&fops)
