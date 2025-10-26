#pragma once
#include <map>
#include <atomic>
#include <vector>
#include <cstdio>
#include <ranges>
#include <chrono>
#include <cstring>
#include <fcntl.h>
#include <iostream>
#include <unistd.h>
#include <algorithm>
#include <libudev.h>
#include <filesystem>
#include <libevdev/libevdev.h>
#include "utils.hpp"
#include "UDPServer.hpp"
#include "SwitchDevice.hpp"

class HandleDevices: public Logger {
public:
    HandleDevices(atomic_bool *stopEv, bool verbose, bool leftOnly, bool rightOnly, const char *_host = nullptr, unsigned int _port = UDP_DEF_PORT):
    Logger::Logger(verbose),
    stopEvent(stopEv), port(_port), host(_host) {
        cout << "Looking for Nintendo Switch controllers..." << endl;

        // loop init stuff
        // get valid device names
        vector<string> devNames(aliases::DEVICE_NAMES.begin(), aliases::DEVICE_NAMES.end());
        auto aliasKeys = views::keys(aliases::DEVICE_ALIASES);
        devNames.insert(devNames.end(), aliasKeys.begin(), aliasKeys.end());
        
        const string combName = "Nintendo Switch Combined Joy-Cons";

        while (*stopEv) {
            vector<SwitchDevice*> slots;
            for (UDPServer *server : servers) {
                for (int i = 0; i < 4; i++) {
                    SwitchDevice *dev = server->slots[i];
                    if (dev == nullptr) continue;
                    slots.push_back(dev);
                }
            }
            vector<struct libevdev*> evDevs;
            vector<struct libevdev*> combined;
            array<vector<struct libevdev*>, MAX_PADS + 1> players;
            for (int i = 0;; i++) {
                string path = "/dev/input/event" + to_string(i);
                // skip blacklisted or already used devices
                bool skip = false;
                if (find(blacklisted.begin(), blacklisted.end(), path) == blacklisted.end()) {
                    for (const SwitchDevice *dev : slots) {
                        if (dev2path(dev->device) == path || dev2path(dev->motionDevice) == path) {
                            skip = true;
                            break;
                        }
                    }
                }
                if (skip) continue;
                
                int fd = open(path.c_str(), O_RDWR | O_CLOEXEC);
                if (fd < 0) break;
                struct libevdev *dev = nullptr;
                if (libevdev_new_from_fd(fd, &dev) < 0) continue;
                
                string name(libevdev_get_name(dev));
                for (auto &n : devNames) {
                    if (name.starts_with(n)) evDevs.push_back(dev);
                    else {
                        libevdev_free(dev);
                        close(fd);
                        goto contMain;
                    }
                }
                if (combName == name) combined.push_back(dev);
                try {
                    players.at(getPlayerId(dev)).push_back(dev);
                } catch (...) {};

                contMain:;
            }
            size_t activeDevices = takenSlots();

            players[0].clear();
            for (int i = 1; i <= MAX_PADS; i++) {
                vector<struct libevdev*> &devices = players[i];
                vector<struct libevdev*> motionDevices;
                struct libevdev *device;
                bool phys = true;
                const char *uniq0 = libevdev_get_uniq(devices[0]);
                THROWNUL(uniq0);
                if (devices.empty()) continue;
                if (devices.size() > 3) {
                    cout << "More than 4 players detected. Ignoring player " << i << "." << endl;
                    for (struct libevdev *dev : devices) {
                        blacklisted.push_back(dev2path(dev));
                    }
                    continue;
                }

                // disconnected then reconnected
                for (const SwitchDevice *slot : slots) {
                    if (i == slot->playerId && slot->name.find("Combined") != string::npos) {
                        addDevices(slot->device, devices, !slot->motionOnly);
                        goto contPlayers;
                    }
                }

                // physical device
                for (struct libevdev *dev : devices) {
                    const char *uniq = libevdev_get_uniq(dev);
                    if (uniq == NULL) continue;
                    if (strcmp(uniq, uniq0) != 0) {
                        phys = false;
                        break;
                    }
                }
                if (phys) {
                    reverse(devices.begin(), devices.end());
                    device = devices[0];
                    devices.erase(devices.begin());
                    motionDevices = devices;
                } else {
                    bool comb = false;
                    for (auto it = devices.begin(); it != devices.end(); it++) {
                        string name(libevdev_get_name(*it));
                        if (name.find("Combined") != string::npos || name.find("Virtual") != string::npos) {
                            device = *it;
                            devices.erase(it);
                            comb = true;
                            break;
                        }
                    }
                    if (!comb) {
                        if (combined.empty()) goto contPlayers;
                        if (combined.size() > 1) {
                            struct udev *ctx = udev_new();
                            THROWNUL(ctx);
                            typedef pair<unsigned long long, struct libevdev*> S_PAIR;
                            vector<S_PAIR> combSort;
                            for (struct libevdev *dev : combined) {
                                S_PAIR cur;
                                cur.second = dev;
                                try {
                                    // find device
                                    struct udev_enumerate *uenum = udev_enumerate_new(ctx);
	                                THROWNUL(uenum);
	                                THROW(udev_enumerate_add_match_sysattr(uenum, "name", filesystem::path(dev2path(dev)).filename().c_str()));

	                                // scan
	                                udev_enumerate_scan_devices(uenum);
	                                struct udev_list_entry *uent = udev_enumerate_get_list_entry(uenum);
	                                THROWNUL(uent);
	                                struct udev_list_entry *ent = nullptr;
	                                udev_list_entry_foreach(ent, uent) {
		                                const char *path = udev_list_entry_get_name(ent);
		                                THROWNUL(path);
		                                struct udev_device *uDev = udev_device_new_from_syspath(ctx, path);
                                        cur.first = udev_device_get_usec_since_initialized(uDev);
		                                udev_device_unref(uDev);
	                                }
	                                udev_enumerate_unref(uenum);
                                } catch (...) {
                                    cur.first = 0;
                                }
                                combSort.push_back(cur);
                            }
	                        udev_unref(ctx);
                            sort(combSort.begin(), combSort.end(), [](const S_PAIR &a, const S_PAIR &b) {
                                return a.first > b.first;
                            });
                            size_t i = 0;
                            for (auto &p : combSort) {
                                combined[i++] = p.second;
                            }
                        }
                        device = combined[0];
                        combined.erase(combined.begin());
                    }
                    motionDevices = devices;
                    sort(motionDevices.begin(), motionDevices.end(), [](const struct libevdev *a, const struct libevdev *b) {
                        const char *aN = libevdev_get_name(a);
                        const char *bN = libevdev_get_name(b);
                        bool aR = aN == NULL ? false : (aliases::resolveDeviceName(string(aN)).find("Right") != string::npos);
                        bool bR = bN == NULL ? false : (string(bN).find("Right") != string::npos);
                        return bR && !aR;
                    });
                    if (leftOnly || rightOnly) {
                        string removed = (leftOnly) ? "Right" : "Left";
                        for (auto it = motionDevices.begin(); it != motionDevices.end(); it++) {
                            const char *name = libevdev_get_name(*it);
                            if (name == NULL) continue;
                            if (aliases::resolveDeviceName(string(name)).find(removed) != string::npos) {
                                motionDevices.erase(it);
                                blacklisted.push_back(dev2path(*it));
                                break;
                            }
                        }
                    }
                }
                
                addDevices(device, motionDevices);

                contPlayers:;
            }
            if (activeDevices != takenSlots()) {
                printSlots();
                activeDevices = takenSlots();
            }
            for (UDPServer *server : servers) {
                for (int i = 0; i < MAX_PADS; i++) {
                    if (server->slots[i] == nullptr) continue;
                    if (!server->slots[i]->connected()) server->slots[i] = nullptr;
                }
            }
            if (activeDevices != takenSlots()) printSlots();
            using namespace std::chrono_literals;
            this_thread::sleep_for(500ms);
        }
        for (UDPServer *server : servers) {
            server->stop();
        }
        exit(0);
    }

    bool addServer(const char *host = nullptr, unsigned int port = UDP_DEF_PORT) {
        try {
            servers.push_back(new UDPServer(isVerbose(), host, port));
        } catch (...) {
            return false;
        }
        servers.back()->start();
        return true;
    }
    void addDevices(struct libevdev *dev, vector<struct libevdev*> motionDevices, bool motionOnly = false) {
        while (motionDevices.size() > 0) {
            for (UDPServer *server : servers) {
                int added = server->addDevices(dev, motionDevices, motionOnly);
                motionDevices = vector<struct libevdev*>(motionDevices.begin() + added, motionDevices.end());
                if (motionDevices.size() == 0) break;
                if (added != 0) motionOnly = true;
            }
            if (motionDevices.size() > 0) {
                size_t offset = 0;
                while (!addServer(host, port + offset++)) {};
            }
        }
    }
    void printSlots() {
        for (UDPServer *server : servers) {
            server->printSlots();
        }
        cout << endl;
    }
    size_t takenSlots() {
        size_t i;
        for (UDPServer *server : servers) {
            i += server->connectedDevices();
        }
        return i;
    }
private:
    vector<UDPServer*> servers;
    vector<string> blacklisted;
    atomic_bool *stopEvent;
    unsigned int port;
    const char *host;
    string dev2path(struct libevdev *dev) {
        int fd = libevdev_get_fd(dev);
        string procF = "/proc/self/fd/" + to_string(fd);
        char path[4096];
        ssize_t r = readlink(procF.c_str(), path, 4096);
        THROWERR(r, "readlink failed");
        path[r] = '\0';
        return string(path);
    }
};