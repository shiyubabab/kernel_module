#ifndef _MLXH_HELPER_H_
#define _MLXH_HELPER_H_

#include <linux/init.h>
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/device.h>

#ifndef MLXH_INFO
#define MLXH_INFO(fmt, ...) pr_info("MLXH INFO: " fmt "\n", ##__VA_ARGS__)
#define MLXH_ERROR(fmt, ...) pr_err("MLXH ERROR: " fmt "\n", ##__VA_ARGS__)
#endif

// =========================================================================
// 1. 声明生命周期钩子函数，并提供弱符号（weak）默认空实现
//    这样具体的实验代码如果有特殊需求，直接重写（Override）这两个函数即可
// =========================================================================
int __init mlxh_experiment_start(void);
void __exit mlxh_experiment_clean(void);

// 弱符号保底实现，防止子实验不实现它们时引发编译阶段的 undefined reference 错误
int __attribute__((weak)) __init mlxh_experiment_start(void) { return 0; }
void __attribute__((weak)) __exit mlxh_experiment_clean(void) {}

// =========================================================================
// 2. 核心大一统设备定义宏
// =========================================================================
#define MLXH_DEFINE_VIRTUAL_DEVICE(dev_name, class_name, fops_ptr)       \
static dev_t _mlxh_dev_num;                                              \
static struct cdev _mlxh_cdev;                                           \
static struct class *_mlxh_class = NULL;                                 \
static struct device *_mlxh_device = NULL;                               \
                                                                         \
static int __init _mlxh_auto_init(void) {                                \
    int ret;                                                             \
    MLXH_INFO("=== Auto Startup [%s] ===", dev_name);                    \
    ret = alloc_chrdev_region(&_mlxh_dev_num, 0, 1, dev_name);           \
    if (ret < 0) return ret;                                             \
    cdev_init(&_mlxh_cdev, fops_ptr);                                    \
    ret = cdev_add(&_mlxh_cdev, _mlxh_dev_num, 1);                       \
    if (ret < 0) goto unreg;                                             \
    _mlxh_class = class_create(class_name);                              \
    if (IS_ERR(_mlxh_class)) { ret = PTR_ERR(_mlxh_class); goto del; }   \
    _mlxh_device = device_create(_mlxh_class, NULL, _mlxh_dev_num,       \
                                 NULL, dev_name);                        \
    if (IS_ERR(_mlxh_device)) {                                          \
        ret = PTR_ERR(_mlxh_device);                                    \
        goto dest;                                                       \
    }                                                                    \
    MLXH_INFO("Virtual node /dev/%s created successfully.", dev_name);    \
                                                                         \
    /* 核心注入：在此处安全调起具体实验的业务初始化逻辑 */               \
    ret = mlxh_experiment_start();                                       \
    if (ret < 0) {                                                       \
        MLXH_ERROR("Experiment startup hook failed! Rolling back...");   \
        goto dest;                                                       \
    }                                                                    \
    return 0;                                                            \
                                                                         \
dest: class_destroy(_mlxh_class);                                        \
del:  cdev_del(&_mlxh_cdev);                                             \
unreg:unregister_chrdev_region(_mlxh_dev_num, 1);                        \
    return ret;                                                          \
}                                                                        \
                                                                         \
static void __exit _mlxh_auto_exit(void) {                               \
    MLXH_INFO("=== Auto Cleanup [%s] ===", dev_name);                     \
                                                                         \
    /* 核心注入：退出时优先安全卸载具体的实验业务（如注销网络钩子）*/    \
    mlxh_experiment_clean();                                             \
                                                                         \
    device_destroy(_mlxh_class, _mlxh_dev_num);                         \
    class_destroy(_mlxh_class);                                          \
    cdev_del(&_mlxh_cdev);                                               \
    unregister_chrdev_region(_mlxh_dev_num, 1);                          \
}                                                                        \
module_init(_mlxh_auto_init);                                            \
module_exit(_mlxh_auto_exit);

#endif /* _MLXH_HELPER_H_ */