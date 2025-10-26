#pragma once
#include <map>
#include <vector>
#include <string>
#include <ranges>
#include <cstring>
#include <algorithm>
#include <stdexcept>
#include <libudev.h>
#include <sys/ioctl.h>
#include <libevdev/libevdev.h>
#include "utils.hpp"

using namespace std;

typedef std::map<std::string, std::string> LEDS_T;
LEDS_T getLedStatus(struct libevdev *dev);

int getPlayerId(struct libevdev *dev);
int getPlayerId(LEDS_T leds);