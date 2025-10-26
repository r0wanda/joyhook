#pragma once
#include <array>
#include <atomic>
#include <future>
#include <chrono>
#include <string>
#include <vector>
#include <cstring>
#include <libevdev/libevdev.h>
#include "dev.hpp"
#include "utils.hpp"
#include "profiles.hpp"

using namespace std;

struct SwitchState {
    map<string, float> state;
    unsigned long long ts;
};

class UDPServer;

class SwitchDevice: public Logger {
public:
    UDPServer *server;
    int index;
    struct libevdev *device;
    struct libevdev *motionDevice;
    bool motionOnly;
    unsigned long long timestamp;
    double lastTimestamp;
    string name;
    string serial;
    array<uint8_t, 6> mac;
    uint8_t connection_type;
    LEDS_T led_status;
    map<int, vector<string>> keymap;
    map<string, float> state;
    future<void> thr;
    atomic_bool _terminateEvent;
    uint8_t battery;
    int playerId;

    SwitchDevice(UDPServer *_server, int _index, struct libevdev *_device, struct libevdev *_motionDevice, bool verbose, bool _motionOnly):
    Logger::Logger(verbose),
    server(_server),
    index(_index),
    device(_device), motionDevice(_motionDevice),
    motionOnly(_motionOnly),
    timestamp(0), lastTimestamp(0),
    _terminateEvent(true) {
        name = libevdev_get_name(device);

        mac.fill(0x00);
        const char *uniq = libevdev_get_uniq(device);
        bool noUniq = uniq == nullptr || strlen(uniq) == 0;
        if (noUniq) serial = "00:00:00:00:00:00";
        else serial = uniq;
        if (!noUniq) for (int i = 0; i < 6; i++) {
            string sN = serial.substr(i * 3, 2);
            int n = stoi(sN, 0, 16);
            mac[i] = static_cast<uint8_t>(n);
        }

        string mName = libevdev_get_name(motionDevice);
        if (mName.find("Grip") == string::npos) connection_type = 0x02;
        else connection_type = 0x01;
        try {
            led_status = getLedStatus(device);
            if (led_status.size() == 0) throw 0;
        } catch (...) {
            VPRINT("Couldn't get led status from default device");
            try {
                led_status = getLedStatus(motionDevice);
                if (led_status.size() == 0) throw 0;
                VPRINT("Got led status from alternate device");
            } catch (...) {
                cout << "Warning: Couldn't get led status from default or alternate device" << endl;
            }
        }

        playerId = getPlayerId(led_status);

        map<string, int> ogKeymap = Profiles.at(aliases::resolveDeviceName(name));
        for (auto &i : ogKeymap) {
            keymap[i.second].push_back(i.first);
            state[i.first] = 0.0;
        }
        state["accel_x"] = 0.0;
        state["accel_y"] = 0.0;
        state["accel_z"] = 0.0;
        state["motion_x"] = 0.0;
        state["motion_y"] = 0.0;
        state["motion_z"] = 0.0;

        //TODO: dbus
        battery = 0;

        thr = async(launch::async, &SwitchDevice::_worker, this);
    }
    void _worker() {
        // add threads to pool
        threads.push_back(async(launch::async, &SwitchDevice::_handle_motion_events, this));
        if (!motionOnly) threads.push_back(async(launch::async, &SwitchDevice::_handle_events, this));

        // check for finished threads
        for (size_t i = 0;;) {
            if (thread_running(&threads[i]) && _terminateEvent.load()) _terminateEvent = false;
            if (++i == threads.size()) i = 0;
        }
        // wait for threads to end
        for (size_t i = 0; i < threads.size(); i++) {
            try {
                threads[i].get();
                VPRINT("Closed thread " + to_string(i));
            } catch (...) {}; // TODO: error handling
        }
    }
    void terminate() {
        _terminateEvent = false;
        try {
            thr.get();
        } catch (...) {}; // TODO: error handling
    }
    bool connected() const {
        return thread_running(&thr);
    }
    unsigned char battery_status() const {
        if (battery == 0) {
            return 0x00;
        } else if (battery < 10) {
            return 0x01;
        } else if (battery < 25) {
            return 0x02;
        } else if (battery < 75) {
            return 0x03;
        } else if (battery < 90) {
            return 0x04;
        } else {
            return 0x05;
        }
    }
    struct SwitchState report() const {
        struct SwitchState sw;
        sw.state = state;
        sw.ts = timestamp;
        return sw;
    }
private:
    vector<future<void>> threads;
    bool thread_running(const future<void> *thr) const {
        if (thr == nullptr) return false;

        using namespace std::chrono_literals;
        future_status stat = thr->wait_for(0ms);
        return stat != future_status::ready;
    }
    void _handle_motion_events();
    void _handle_events();
    double ev_ts(const struct input_event &ev) {
        return (double)ev.time.tv_sec + (ev.time.tv_usec / 1000000.0);
    }
};