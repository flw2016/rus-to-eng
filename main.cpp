#include <libevdev-1.0/libevdev/libevdev.h>
#include <iostream>
#include <errno.h>
#include <fcntl.h>
#include <linux/input-event-codes.h>

struct libevdev *dev = NULL;
	int fd;
	int rc = 1;
	int main(){
	fd = open("/dev/input/event0", O_RDONLY|O_NONBLOCK);
	rc = libevdev_new_from_fd(fd, &dev);
	if (rc < 0) {
	        std::cerr << "Failed to init libevdev \n";
	        return(1);
	}
	std::cout<<"Input device name: " << libevdev_get_name(dev);
	std::cout<<" Input device ID: " << libevdev_get_id_bustype(dev) <<
		   " id_vendor: "       << libevdev_get_id_vendor(dev) <<
		   " id_product: "      << libevdev_get_id_product(dev)<<"\n";
	do {
	        struct input_event ev;
	        rc = libevdev_next_event(dev, LIBEVDEV_READ_FLAG_NORMAL, &ev);
	        if (rc == 0){
			auto event_type = libevdev_event_type_get_name(ev.type);
			auto event_code = libevdev_event_code_get_name(ev.type, ev.code);
			auto event_value = ev.value;
	                std::cout<<"Event: " <<
	                       event_type << "+" <<
	                       event_code << "+" <<
	                       event_value << "\n";
			if (ev.code == KEY_ESC && ev.value == 1) break;
		}
	} while (rc == 1 || rc == 0 || rc == -EAGAIN);
	libevdev_free(dev);
}
