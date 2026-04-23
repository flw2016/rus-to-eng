#include <libevdev/libevdev.h>
#include <fcntl.h>
#include <unistd.h>
#include <iostream>
#include <cstring>

int main() {
    const char* path = "/dev/input/event0";  // замени на свой, если знаешь точно
    
    int fd = open(path, O_RDONLY);
    if (fd < 0) {
        std::cerr << "Cannot open " << path << ": " << strerror(errno) << std::endl;
        return 1;
    }
    
    libevdev* dev = nullptr;
    int rc = libevdev_new_from_fd(fd, &dev);
    if (rc < 0) {
        std::cerr << "libevdev_new_from_fd failed: " << strerror(-rc) << std::endl;
        close(fd);
        return 1;
    }
    
    std::cout << "Device: " << libevdev_get_name(dev) << std::endl;
    
    rc = libevdev_grab(dev, LIBEVDEV_GRAB);
    if (rc < 0) {
        std::cerr << "GRAB FAILED: " << strerror(-rc) << std::endl;
    } else {
        std::cout << "GRAB SUCCESS!" << std::endl;
    }
    
    sleep(2);  // подержим захват 2 секунды
    
    libevdev_grab(dev, LIBEVDEV_UNGRAB);
    libevdev_free(dev);
    close(fd);
    
    return 0;
}
