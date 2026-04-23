#include <unordered_map>
#include <unistd.h>
#include <libevdev-1.0/libevdev/libevdev.h>
#include <libevdev-1.0/libevdev/libevdev-uinput.h>
#include <iostream>
#include <errno.h>
#include <fcntl.h>
#include <linux/input-event-codes.h>
#include <memory>
#include <string>
#include <glob.h>
#include <cstring>

struct key_instruct{
	int key_code;
	bool needs_shift;
};

const int required_keys[] = {
    KEY_A, KEY_B, KEY_C, KEY_D, KEY_E, KEY_F, KEY_G, KEY_H, KEY_I, KEY_J,
    KEY_K, KEY_L, KEY_M, KEY_N, KEY_O, KEY_P, KEY_Q, KEY_R, KEY_S, KEY_T,
    KEY_U, KEY_V, KEY_W, KEY_X, KEY_Y, KEY_Z,

    KEY_0, KEY_1, KEY_2, KEY_3, KEY_4, KEY_5, KEY_6, KEY_7, KEY_8, KEY_9,

    KEY_F1, KEY_F2, KEY_F3, KEY_F4, KEY_F5, KEY_F6, KEY_F7, KEY_F8, KEY_F9,
    KEY_F10, KEY_F11, KEY_F12,

    KEY_ESC, KEY_TAB, KEY_CAPSLOCK, KEY_LEFTSHIFT, KEY_RIGHTSHIFT,
    KEY_LEFTCTRL, KEY_RIGHTCTRL, KEY_LEFTALT, KEY_RIGHTALT,
    KEY_SPACE, KEY_ENTER, KEY_BACKSPACE,

    KEY_INSERT, KEY_DELETE, KEY_HOME, KEY_END, KEY_PAGEUP, KEY_PAGEDOWN,
    KEY_UP, KEY_DOWN, KEY_LEFT, KEY_RIGHT,

    KEY_MINUS, KEY_EQUAL, KEY_LEFTBRACE, KEY_RIGHTBRACE, KEY_BACKSLASH,
    KEY_SEMICOLON, KEY_APOSTROPHE, KEY_GRAVE, KEY_COMMA, KEY_DOT, KEY_SLASH,

    KEY_SYSRQ, KEY_SCROLLLOCK, KEY_PAUSE, KEY_MENU, KEY_LEFTMETA, KEY_RIGHTMETA,
    KEY_NUMLOCK, KEY_KPSLASH, KEY_KPASTERISK, KEY_KPMINUS, KEY_KPPLUS,
    KEY_KPENTER, KEY_KPDOT, KEY_KP0, KEY_KP1, KEY_KP2, KEY_KP3, KEY_KP4,
    KEY_KP5, KEY_KP6, KEY_KP7, KEY_KP8, KEY_KP9
};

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

std::unordered_map <char, key_instruct> char_to_key = {
	{'a', {KEY_A, false}}, {'b', {KEY_B, false}}, {'B', {KEY_B, true}},
	{'c', {KEY_C, false}}, {'e', {KEY_E, false}}, {'g', {KEY_G, false}},
	{'H', {KEY_H, true}}, {'I', {KEY_I, true}}, {'J', {KEY_J, true}},
	{'l', {KEY_L, false}}, {'M', {KEY_M, true}}, {'n', {KEY_N, false}},
	{'o', {KEY_O, false}}, {'r', {KEY_R, false}}, {'T', {KEY_T, true}},
	{'u', {KEY_U, false}}, {'x', {KEY_X, false}}, {'y', {KEY_Y, false}},
	{'0', {KEY_0, false}}, {'3', {KEY_3, false}}, {'4', {KEY_4, false}},
	{'6', {KEY_6, false}}, {'9', {KEY_9, false}}, {',', {KEY_COMMA, false}}, {'{', {KEY_LEFTBRACE, true}},
	{'}', {KEY_RIGHTBRACE, true}}, {'`', {KEY_GRAVE, false}}
};

struct libevdev_deleter{
	void operator()(libevdev* ptr)const{
		if(ptr != nullptr) libevdev_free(ptr);
	}
};

class FileDescriptor {
	int fd_;
public:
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

void send_letters(libevdev_uinput *uidev, int code, int value){
	for(char key : visual_map[code]){
		if(char_to_key[key].needs_shift){
			libevdev_uinput_write_event(uidev, EV_KEY, KEY_LEFTSHIFT, 1);
			libevdev_uinput_write_event(uidev, EV_SYN, SYN_REPORT, 0);
			std::cout<<"Успешно отправлена: "<< key << " с кодом: "<<value;
			usleep(5000);
		}
		libevdev_uinput_write_event(uidev, EV_KEY, char_to_key[key].key_code, value);
		libevdev_uinput_write_event(uidev, EV_SYN, SYN_REPORT, 0);
		std::cout<<"Успешно отправлена: "<< key << " с кодом: "<<value;
		if(char_to_key[key].needs_shift){
			libevdev_uinput_write_event(uidev, EV_KEY, KEY_LEFTSHIFT, 0);
			libevdev_uinput_write_event(uidev, EV_SYN, SYN_REPORT, 0);
			std::cout<<"Успешно отправлена: "<< key << " с кодом: "<<value;
			usleep(5000);
		}
	}
}

int main(){
	int rc = 1;
	bool find_keyboard = false;
	glob_t glob_result;
	std::string varmilo_path;
	if (glob("/dev/input/event*", 0, NULL, &glob_result) != 0) {
		std::cerr << "Failed to find any event devices\n";
		return 1;
	}
	struct libevdev *fake_dev = libevdev_new();
	libevdev_set_name(fake_dev, "My Virtual Device");
	libevdev_enable_event_type(fake_dev, EV_KEY);
	for (int code : required_keys) {
    		libevdev_enable_event_code(fake_dev, EV_KEY, code, NULL);
	}
	struct libevdev_uinput *uidev;
	int err = libevdev_uinput_create_from_device(fake_dev, LIBEVDEV_UINPUT_OPEN_MANAGED, &uidev);
	sleep(1);
	using libevdev_ptr = std::unique_ptr<libevdev, libevdev_deleter>;
	libevdev_ptr dev(nullptr);
	for(int i = 0; i < glob_result.gl_pathc; i++){
		const char* path = glob_result.gl_pathv[i];
		FileDescriptor fd(path, O_RDONLY|O_NONBLOCK);
		libevdev_ptr temp_dev(nullptr);
		if(!fd.valid()) continue;
		libevdev* raw_dev = nullptr;
		rc = libevdev_new_from_fd(fd.get(), &raw_dev);
		if (rc < 0) {
	        	std::cerr << "Failed to init libevdev \n";
	        	return(1);
		}
		temp_dev.reset(raw_dev);
		if(libevdev_get_name(temp_dev.get())==nullptr) {continue;}

		if(strstr(libevdev_get_name(temp_dev.get()), "Varmilo") != nullptr){std::cout << libevdev_get_name(temp_dev.get());find_keyboard = true; varmilo_path = path; break;}
	}
	if(find_keyboard == false){std::cerr << "Failed to find your Varmillo keyboard!"; return(1);}
	FileDescriptor fd(varmilo_path.c_str(), O_RDONLY|O_NONBLOCK);
	libevdev* raw_dev = nullptr;
	rc = libevdev_new_from_fd(fd.get(), &raw_dev);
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
			if (visual_map.find(ev.code) != visual_map.end()) {
				send_letters(uidev, ev.code, ev.value);
				std::cout <<"\n"<< visual_map[ev.code] <<"\n";
			}
		}
		else if (rc == -EAGAIN) usleep(1000);
	} while (rc == 1 || rc == 0 || rc == -EAGAIN);
	libevdev_uinput_destroy(uidev);
	globfree(&glob_result);
}
