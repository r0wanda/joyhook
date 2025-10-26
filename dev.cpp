#include "dev.hpp"

LEDS_T getLedStatus(struct libevdev *dev) {
	LEDS_T leds;
	struct udev *ctx = udev_new();
	THROWNUL(ctx);

	// find device (given device is evdev, get udev)
	struct udev_enumerate *uenum = udev_enumerate_new(ctx);
	THROWNUL(uenum);
	const char *uniq = libevdev_get_uniq(dev);
	THROWNUL(uniq);
	const char *name = libevdev_get_name(dev);
	THROWNUL(name);
	udev_enumerate_add_match_subsystem(uenum, "input");
	THROW(udev_enumerate_add_match_sysattr(uenum, "uniq", uniq));
	THROW(udev_enumerate_add_match_sysattr(uenum, "name", name));

	// scan
	udev_enumerate_scan_devices(uenum);
	struct udev_list_entry *uent = udev_enumerate_get_list_entry(uenum);
	THROWNUL(uent);
	struct udev_list_entry *ent = nullptr;
	udev_list_entry_foreach(ent, uent) {
		const char *path = udev_list_entry_get_name(ent);
		THROWNUL(path);
		struct udev_device *cur_dev = udev_device_new_from_syspath(ctx, path);
		const char *cname = udev_device_get_sysname(cur_dev);
		string name;
		const size_t len = strlen(cname);
		for (size_t i = len - 1; i >= 0; i--) {
			char ch = cname[i];
			if (ch == ':') break;
			THROWERR(i - 1, "udev: sysname invalid");
			name.insert(name.begin(), ch);
		}
		const char *status = udev_device_get_sysattr_value(cur_dev, "brightness");
		leds[name] = status[0];
		udev_device_unref(cur_dev);
	}
	udev_enumerate_unref(uenum);
	udev_unref(ctx);
	return leds;
}

int getPlayerId(struct libevdev *dev) {
	LEDS_T leds = getLedStatus(dev);
	if (leds.empty()) {
		int fd = libevdev_get_fd(dev);
		char bytes[(LED_MAX * 7) / 8];
		memset(bytes, 0, sizeof bytes);

		ioctl(fd, EVIOCGLED(sizeof(bytes)), &bytes);
		int len = 0;
		for (int i = 0; i <= LED_MAX; i++) {
			if (bytes[i / 8] & (1 << (i % 8))) len++;
		}
		return len;
	}
	return getPlayerId(leds);
}
int getPlayerId(LEDS_T leds) {
	int player = 0;
	auto _keys = views::keys(leds);
	vector<string> keys(_keys.begin(), _keys.end());
	sort(keys.begin(), keys.end());
	for (auto &led : keys) {
		if (led.find("player") != string::npos) {
			if (leds.at(led) == "1") player++;
			else break;
		}
	}
	return player;
}
