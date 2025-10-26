#include "UDPServer.hpp"
#include "SwitchDevice.hpp"

Message UDPServer::_resPorts(size_t index) {
    SwitchDevice *dev = slots[index];
    THROWNULERR(dev, "Invalid device");
    return _resPorts(dev);
}
Message UDPServer::_resPorts(SwitchDevice *dev) {
    return Message("ports", dev);
}

inline const uint8_t UDPServer::getBtns(struct SwitchState sw, string key, int lshift) {
    return (utils::abs_to_button(utils::get_or(sw.state, key, 0.0f)) / 255) << lshift;
}
inline const uint8_t UDPServer::getBtns255(struct SwitchState sw, string key) {
    return utils::abs_to_button(utils::get_or(sw.state, key, 0.0f));
}

void UDPServer::report(const SwitchDevice *dev, bool reportMotion) {
    SwitchState state = dev->report();
    array<float, 6> sensors;
    sensors.fill(0.0);
    sensors[0] = state.state["accel_y"];
    sensors[1] = -state.state["accel_z"];
    sensors[2] = state.state["accel_x"];
    if (reportMotion) {
        sensors[3] = -state.state["motion_y"];
        sensors[4] = -state.state["motion_z"];
        sensors[5] = state.state["motion_x"];
    }

    uint8_t btns1 = 0x00;
    btns1 |= getBtns(state, "button_share");
    btns1 |= getBtns(state, "button_l3", 1);
    btns1 |= getBtns(state, "button_r3", 2);
    btns1 |= getBtns(state, "button_options", 3);
    btns1 |= getBtns(state, "dpad_up", 4);
    btns1 |= getBtns(state, "dpad_right", 5);
    btns1 |= getBtns(state, "dpad_down", 6);
    btns1 |= getBtns(state, "dpad_left", 7);

    uint8_t btns2 = 0x00;
    btns2 |= getBtns(state, "button_l2");
    btns2 |= getBtns(state, "button_r2", 1);
    btns2 |= getBtns(state, "button_l1", 2);
    btns2 |= getBtns(state, "button_r1", 3);
    btns2 |= getBtns(state, "button_triangle", 4);
    btns2 |= getBtns(state, "button_circle", 5);
    btns2 |= getBtns(state, "button_cross", 6);
    btns2 |= getBtns(state, "button_square", 7);

    #define UDP_REPORT_DATA_SZ 69
    unsigned char data[UDP_REPORT_DATA_SZ] = {
        0x01, // active [0]
        // counter placeholder [1]
        0x00, 0x00,
        0x00, 0x00,
        btns1, btns2, // buttons [5]
        utils::abs_to_button(utils::get_or(state.state, (string)"button_ps", 0.0f)), // ps [7]
        0x00, // touch [8]
        // positions [9]
        static_cast<uint8_t>(lround(utils::get_or(state.state, (string)"left_analog_x", 0.0f) * 127) + 128),
        static_cast<uint8_t>(lround(utils::get_or(state.state, (string)"left_analog_y", 0.0f) * 127) + 128),
        static_cast<uint8_t>(lround(utils::get_or(state.state, (string)"right_analog_x", 0.0f) * 127) + 128),
        static_cast<uint8_t>(lround(utils::get_or(state.state, (string)"right_analog_y", 0.0f) * 127) + 128),
        // dpad [13]
        getBtns255(state, "dpad_left"),
        getBtns255(state, "dpad_down"),
        getBtns255(state, "dpad_right"),
        getBtns255(state, "dpad_up"),
        // buttons [17]
        getBtns255(state, "button_square"),
        getBtns255(state, "button_cross"),
        getBtns255(state, "button_circle"),
        getBtns255(state, "button_triangle"),
        // shoulder [21]
        getBtns255(state, "button_r1"),
        getBtns255(state, "button_l1"),
        getBtns255(state, "button_r2"),
        getBtns255(state, "button_l2"),
        // track pad [25]
        0x00, 0x00,

        0x00, 0x00,
        0x00, 0x00,
        
        0x00, 0x00,
        
        0x00, 0x00,
        0x00, 0x00,
        // motion data ts [37]
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        // accel & gyro [45] -> [68]
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00
    };
    const unsigned char *count = utils::i2uc<uint32_t>(counter);
    const unsigned char *ts = utils::i2uc<unsigned long long>(state.ts);
    const unsigned char *accelgyro = utils::ii2uc<float>(sensors);
    memcpy(data + 1, count, 4);
    memcpy(data + 37, ts, sizeof(unsigned long long));
    memcpy(data + 45, accelgyro, sizeof(float) * 6);
    free((void*)count);
    free((void*)ts);
    free((void*)accelgyro);

    counter++;
    _resData(dev->index, Message("data", dev, data, UDP_REPORT_DATA_SZ));
}
void UDPServer::reportClean(const SwitchDevice *dev) {
    _resData(dev->index, Message("data", dev));
}
int UDPServer::addDevice(struct libevdev *dev, struct libevdev *motionDevice, bool motionOnly) {
    for (int i = 0; i < 4; i++) {
        if (slots[i] == nullptr) {
            slots[i] = new SwitchDevice(this, i, dev, motionDevice, isVerbose(), motionOnly);
            return i;
        }
    }
    return MAX_PADS;
}
int UDPServer::addDevices(struct libevdev *dev, vector<struct libevdev*> motionDevices, bool motionOnly) {
    int i = -1;
    for (struct libevdev *mDev : motionDevices) {
        i++;
        if (addDevice(dev, mDev, (i == 0 ? motionOnly : true)) == MAX_PADS) return i;
    }
    return ++i;
}
void UDPServer::printSlots() {
    using namespace utils;
    cout << text::BOLD << text::center(" 127.0.0.1:" + to_string(port) + " ", 55, '=') << text::END << endl;
    cout << text::BOLD
         << text::lAlign("Device", 14) << " "
         << text::lAlign("LED Status", 12) << " "
         << text::lAlign("Battery Lv", 12) << " "
         << text::lAlign("MAC Addr", 12) << text::END << endl;
    for (int i = 0; i < 4;) {
        if (slots[i] == nullptr) {
            cout << ++i << " 🗙 " << endl;
            break;
        }
        string dev = to_string(++i) + " ";
        if (slots[i]->name.find("Left") != string::npos) {
            dev += "🕹️ L";
        } else if (slots[i]->name.find("Right") != string::npos) {
            dev += "🕹️ R";
        } else if (slots[i]->name.find("Combined") != string::npos) {
            dev += "🎮 L+R";
        } else {
            dev += "🎮 Pro";
        }

        string leds = "";
        for (auto &led : slots[i]->led_status) {
            if (led.first.find("player") != string::npos) leds += (led.second == "1" ? "■ " : "□ ");
        }
        if (leds.empty()) leds = "?";

        string battery = "";
        wchar_t bChar = L' ';
        if (slots[i]->battery != 0) {
            bChar = L'▁';
            battery += to_string(slots[i]->battery) + " ";
            bChar += slots[i]->battery * 7 / 100;
        } else {
            battery = "🗙";
        }
        printf("%s %s %s%s%lc%s%s %s\r%s\n",
            text::lAlign("", 14).c_str(),
            text::wrap(text::lAlign(leds, 12), text::GREEN).c_str(),
            text::GREEN.c_str(), battery.c_str(), bChar, text::lAlign(battery.size() + 1, 12).c_str(), text::END.c_str(),
            text::lAlign(slots[i]->serial, 12).c_str(),
            dev.c_str());
    }
    cout << text::BOLD << text::center("", 55, '=') << text::END << endl;
}

void UDPServer::stop() {
    for (int i = 0; i < 4; i++) {
        if (slots[i] == nullptr) continue;
        try {
            slots[i]->terminate();
        } catch (...) {};
    }
    stopEvent = false;
    const unsigned char blank[0] = {};
    int stopS;
    THROWERR(stopS = socket(AF_INET, SOCK_DGRAM, 0), "Socket creation error");

    sendto(stopS, blank, 0, 0, (struct sockaddr*)&servaddr, sizeof(servaddr));
    try {
        thread.get();
    } catch (...) {
        // TODO: error handling
    }
    close(stopS);
}
