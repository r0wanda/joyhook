#pragma once
#include <map>
#include <array>
#include <string>
#include <linux/input-event-codes.h>
#include "utils.hpp"

using namespace std;

namespace aliases {
    const array<const string, 5> DEVICE_NAMES = {
        "Nintendo Switch Left Joy-Con",
        "Nintendo Switch Right Joy-Con",
        "Nintendo Switch Pro Controller",
        "Nintendo Switch Virtual Pro Controller",
        "Nintendo Switch Combined Joy-Cons"
    };
    const map<string, string> DEVICE_ALIASES = {
        {"Joy-Con (L)",                       "Nintendo Switch Left Joy-Con"},
        {"Joy-Con (R)",                       "Nintendo Switch Right Joy-Con"},
        {"Pro Controller",                    "Nintendo Switch Pro Controller"},
        {"Nintendo Co., Ltd. Pro Controller",  "Nintendo Switch Pro Controller"},
        {"Nintendo.Co.Ltd. Pro Controller",   "Nintendo Switch Pro Controller"}
    };
    constexpr string resolveDeviceName(const string alias_or_name) {
        return utils::get_or(DEVICE_ALIASES, alias_or_name, alias_or_name);
    }
};

const map<string, map<string, int>> Profiles({
	{
		"Nintendo Switch Combined Joy-Cons",
		{
			{ "left_analog_x", ABS_X },
			{ "-left_analog_y", ABS_Y },
			{ "right_analog_x", ABS_RX },
			{ "-right_analog_y", ABS_RY },
			{ "dpad_up", BTN_DPAD_UP },
			{ "dpad_down", BTN_DPAD_DOWN },
			{ "dpad_left", BTN_DPAD_LEFT },
			{ "dpad_right", BTN_DPAD_RIGHT },
			{ "button_cross", BTN_SOUTH },
			{ "button_circle", BTN_EAST },
			{ "button_square", BTN_WEST },
			{ "button_triangle", BTN_NORTH },
			{ "button_l1", BTN_TL },
			{ "button_l2", BTN_TL2 },
			{ "button_l3", BTN_THUMBL },
			{ "button_r1", BTN_TR },
			{ "button_r2", BTN_TR2 },
			{ "button_r3", BTN_THUMBR },
			{ "button_share", BTN_SELECT },
			{ "button_options", BTN_START },
			{ "button_ps", BTN_MODE }
		}
	},
	{
		"Nintendo Switch Left Joy-Con",
		{
			{ "left_analog_x", ABS_X },
			{ "-left_analog_y", ABS_Y },
			{ "right_analog_x", ABS_RX },
			{ "-right_analog_y", ABS_RY },
			{ "dpad_up", BTN_DPAD_UP },
			{ "dpad_down", BTN_DPAD_DOWN },
			{ "dpad_left", BTN_DPAD_LEFT },
			{ "dpad_right", BTN_DPAD_RIGHT },
			{ "button_cross", BTN_SOUTH },
			{ "button_circle", BTN_EAST },
			{ "button_square", BTN_WEST },
			{ "button_triangle", BTN_NORTH },
			{ "button_l1", BTN_TL },
			{ "button_l2", BTN_TL2 },
			{ "button_l3", BTN_THUMBL },
			{ "button_r1", BTN_TR },
			{ "button_r2", BTN_TR2 },
			{ "button_r3", BTN_THUMBR },
			{ "button_share", BTN_SELECT },
			{ "button_options", BTN_START },
			{ "button_ps", BTN_MODE }
		}
	},
	{
		"Nintendo Switch Pro Controller",
		{
			{ "left_analog_x", ABS_X },
			{ "-left_analog_y", ABS_Y },
			{ "right_analog_x", ABS_RX },
			{ "-right_analog_y", ABS_RY },
			{ "dpad_up", -ABS_HAT0Y },
			{ "dpad_down", ABS_HAT0Y },
			{ "dpad_left", -ABS_HAT0X },
			{ "dpad_right", ABS_HAT0X },
			{ "button_cross", BTN_SOUTH },
			{ "button_circle", BTN_EAST },
			{ "button_square", BTN_WEST },
			{ "button_triangle", BTN_NORTH },
			{ "button_l1", BTN_TL },
			{ "button_l2", BTN_TL2 },
			{ "button_l3", BTN_THUMBL },
			{ "button_r1", BTN_TR },
			{ "button_r2", BTN_TR2 },
			{ "button_r3", BTN_THUMBR },
			{ "button_share", BTN_SELECT },
			{ "button_options", BTN_START },
			{ "button_ps", BTN_MODE }
		}
	},
	{
		"Nintendo Switch Right Joy-Con",
		{
			{ "left_analog_x", ABS_X },
			{ "-left_analog_y", ABS_Y },
			{ "right_analog_x", ABS_RX },
			{ "-right_analog_y", ABS_RY },
			{ "dpad_up", BTN_DPAD_UP },
			{ "dpad_down", BTN_DPAD_DOWN },
			{ "dpad_left", BTN_DPAD_LEFT },
			{ "dpad_right", BTN_DPAD_RIGHT },
			{ "button_cross", BTN_SOUTH },
			{ "button_circle", BTN_EAST },
			{ "button_square", BTN_WEST },
			{ "button_triangle", BTN_NORTH },
			{ "button_l1", BTN_TL },
			{ "button_l2", BTN_TL2 },
			{ "button_l3", BTN_THUMBL },
			{ "button_r1", BTN_TR },
			{ "button_r2", BTN_TR2 },
			{ "button_r3", BTN_THUMBR },
			{ "button_share", BTN_SELECT },
			{ "button_options", BTN_START },
			{ "button_ps", BTN_MODE }
		}
	},
	{
		"Nintendo Switch Virtual Pro Controller",
		{
			{ "left_analog_x", ABS_X },
			{ "-left_analog_y", ABS_Y },
			{ "right_analog_x", ABS_RX },
			{ "-right_analog_y", ABS_RY },
			{ "-dpad_up", ABS_HAT0Y },
			{ "dpad_down", ABS_HAT0Y },
			{ "-dpad_left", ABS_HAT0X },
			{ "dpad_right", ABS_HAT0X },
			{ "button_cross", BTN_SOUTH },
			{ "button_circle", BTN_EAST },
			{ "button_square", BTN_WEST },
			{ "button_triangle", BTN_NORTH },
			{ "button_l1", BTN_TL },
			{ "button_l2", BTN_TL2 },
			{ "button_l3", BTN_THUMBL },
			{ "button_r1", BTN_TR },
			{ "button_r2", BTN_TR2 },
			{ "button_r3", BTN_THUMBR },
			{ "button_share", BTN_SELECT },
			{ "button_options", BTN_START },
			{ "button_ps", BTN_MODE }
		}
	}
});