#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/mman.h>
#include <string.h>

#define SHM_SIZE (4 * 1024)

int main() {
    // 1. 打开我们的驱动节点
    int fd = open("/dev/mlxh_mmap_dev", O_RDWR);
    if (fd < 0) {
        perror("Failed to open device");
        return -1;
    }

    // 2. 核心黑魔法：发起 mmap 系统调用
    // 映射成功后，user_ptr 会直接指向那块由内核驱动申请的物理内存！
    char *user_ptr = mmap(NULL, SHM_SIZE, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (user_ptr == MAP_FAILED) {
        perror("mmap failed");
        close(fd);
        return -1;
    }

    // 3. 验证第一步：直接用指针读取内核留下的初始数据
    printf("[App] 刚映射完成，直接用指针读出的内容: %s\n", user_ptr);

    // 4. 验证第二步：零拷贝写入！
    // 注意：我们在这里没有调用任何 write() 系统调用！
    // 我们直接用标准 C 库的 strcpy 往这个内存指针里写数据！
    printf("[App] 正在通过指针偷偷修改内存数据...\n");
    strcpy(user_ptr, "Arch Linux Zen Rules! Data written by App via pure pointer.");

    printf("[App] 修改完毕。你可以去检查 dmesg 日志，或者直接卸载驱动看结果了！\n");

    // 解除映射并关闭文件
    munmap(user_ptr, SHM_SIZE);
    close(fd);
    return 0;
}