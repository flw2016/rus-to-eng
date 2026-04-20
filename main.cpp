#include <unordered_map>
#include <unistd.h>
#include <libevdev-1.0/libevdev/libevdev.h>
#include <iostream>
#include <errno.h>
#include <fcntl.h>
#include <linux/input-event-codes.h>
#include <memory>
#include <string>

std::unordered_map <int, std::string> visual_map = {
	{KEY_A, "0I0"}, {KEY_B, "u"}, {KEY_C, "c"}, {KEY_D, "B"},
	{KEY_E, "y"}, {KEY_F, "a"}, {KEY_G, "n"}, {KEY_H, "p"},
	{KEY_I, "III"}, {KEY_J, "o"}, {KEY_K, "JI"}, {KEY_L, "g"},
	{KEY_M, "b"}, {KEY_N, "T"}, {KEY_O, "III,"}, {KEY_P, "3"},
	{KEY_Q, "`u"}, {KEY_R, "K"}, {KEY_S, "bl"}, {KEY_T, "e"},
	{KEY_U, "r"}, {KEY_V, "M"}, {KEY_W, "u,"}, {KEY_X, "4"},
	{KEY_Y, "H"}, {KEY_Z, "9I"}, {KEY_COMMA, "6"}, {KEY_DOT, "I0"},
	{KEY_SEMICOLON, "}I{"}, {KEY_APOSTROPHE, "3"}, {KEY_LEFTBRACE, "x"}, {KEY_RIGHTBRACE, "`b"}
};

struct libevdev_deleter{
	void operator()(libevdev* ptr)const{
		if(ptr != nullptr) libevdev_free(ptr);
	}
};

class FileDescriptor {
public:
    int fd_;
    FileDescriptor(const char* path, int flags) : fd_(open(path, flags)) {}
    ~FileDescriptor() { if (fd_ != -1) close(fd_); }
    int get() const { return fd_; }
    bool valid() const { return fd_ != -1; }
};
class device_grabber{
private:
	libevdev* dev_;
	int grab_rc;
public:
	device_grabber(libevdev* dev) {
		dev_ = dev;
		grab_rc = libevdev_grab(dev_, LIBEVDEV_GRAB);
	}
	~device_grabber() {
		libevdev_grab(dev_, LIBEVDEV_UNGRAB);
	}
	void check_rc(){
		if(grab_rc < 0) std::cerr << "Error to take a device!";
	}
};

int main(){
	int rc = 1;

	using libevdev_ptr = std::unique_ptr<libevdev, libevdev_deleter>;
	libevdev_ptr dev(nullptr);
	FileDescriptor fd("/dev/input/event0", O_RDONLY|O_NONBLOCK);
	libevdev* raw_dev = nullptr;
	rc = libevdev_new_from_fd(fd.fd_, &raw_dev);
	if (rc < 0) {
	        std::cerr << "Failed to init libevdev \n";
	        return(1);
	}
	dev.reset(raw_dev);
	device_grabber grabber(dev.get());
	grabber.check_rc();
	std::cout<<"Input device name: " << libevdev_get_name(dev.get());
	std::cout<<" Input device ID: " << libevdev_get_id_bustype(dev.get()) <<
		   " id_vendor: "       << libevdev_get_id_vendor(dev.get()) <<
		   " id_product: "      << libevdev_get_id_product(dev.get())<<"\n";
	do {
	        struct input_event ev;
	        rc = libevdev_next_event(dev.get(), LIBEVDEV_READ_FLAG_NORMAL, &ev);
	        if (rc == 0){
			auto event_type = libevdev_event_type_get_name(ev.type);
			auto event_code = libevdev_event_code_get_name(ev.type, ev.code);
			auto event_value = ev.value;
	                std::cout<<"Event: " <<
	                       event_type << "+" <<
	                       event_code << "+" <<
	                       event_value << "\n";
			if (ev.code == KEY_ESC && ev.value == 1) break;
			if (visual_map.find(ev.code) != visual_map.end()) std::cout <<"\n"<< visual_map[ev.code] <<"\n";
		}
		else if (rc == -EAGAIN) usleep(1000);
	} while (rc == 1 || rc == 0 || rc == -EAGAIN);
}
