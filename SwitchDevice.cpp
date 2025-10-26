#include "SwitchDevice.hpp"
#include "UDPServer.hpp"

void SwitchDevice::_handle_motion_events() {
    VPRINT("Motion events task started for " + string(libevdev_get_name(device)));
    int status = 1;
    do {
        struct input_event ev;
        status = libevdev_next_event(motionDevice, LIBEVDEV_READ_FLAG_NORMAL, &ev);
        if (status != 0) continue;

        if (ev.type == EV_ABS) {
            int res = libevdev_get_abs_resolution(motionDevice, ev.code);
            switch (ev.code) {
                case ABS_RX:
                    state["motion_x"] += ev.value / res;
                    break;
                case ABS_RY:
                    state["motion_y"] += ev.value / res;
                    break;
                case ABS_RZ:
                    state["motion_z"] += ev.value / res;
                    break;
                case ABS_X:
                    state["accel_x"] = ev.value / res;
                    break;
                case ABS_Y:
                    state["accel_y"] = ev.value / res;
                    break;
                case ABS_Z:
                    state["accel_z"] = ev.value / res;
                    break;
            }
            switch (ev.code) {
                case ABS_X:
                case ABS_Y:
                case ABS_Z:
                    struct timeval t = utils::now();
                    timestamp = t.tv_sec * (int)1e6 + t.tv_usec;
                    server->report(this, true);
                    break;
            }
        } else if (ev.type == EV_MSC) {
            if (ev.code == MSC_TIMESTAMP) {
                double ts = ev_ts(ev);
                if (ts - lastTimestamp >= 1.0 / 240.0) {
                    server->report(this, true);
                    state["motion_x"] = 0.0;
                    state["motion_y"] = 0.0;
                    state["motion_z"] = 0.0;
                    lastTimestamp = ts;
                }
            }
        }
    } while (_terminateEvent.load() && (status == 1 || status == 0 || status == -EAGAIN));
    VPRINT("Motion events task ended");
}
void SwitchDevice::_handle_events() {
    VPRINT("Input events task started for device " + name);
    int status = 1;
    do {
        struct input_event ev;
        status = libevdev_next_event(device, LIBEVDEV_READ_FLAG_NORMAL, &ev);
        if (status != 0) continue;

        if (ev.type == SYN_REPORT) {
            server->report(this);
        } else if (ev.type == EV_KEY) {
            vector<string> ps_keys;
            try {
                ps_keys = keymap.at((int)ev.code);
            } catch (...) {
                continue;
            }
            for (const string &ps_key : ps_keys) {
                if (ev.value) state[ps_key] = 0xFF;
                else state[ps_key] = 0x00;
            }
        } else if (ev.type == EV_ABS) {
            vector<string> ps_keys;
            try {
                ps_keys = keymap.at((int)ev.code);
            } catch (...) {
                continue;
            }
            int absMax = libevdev_get_abs_maximum(device, ev.code);
            for (const string &ps_key : ps_keys) {
                bool negate = ps_key.at(0) == '-';
                state[ps_key.substr(negate ? 1 : 0)] = utils::clamp<float>(ev.value / (float)absMax, -1.0, 1.0) * (negate ? -1 : 1);
            }
        }
    } while (_terminateEvent.load() && (status == 1 || status == 0 || status == -EAGAIN));
    VPRINT("Input events task ended");
}