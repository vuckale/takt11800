// SPDX-License-Identifier: GPL-2.0-or-later

#include "eeconfig.h"
#include "keycode.h"
#include "raw_hid.h"
#include "timer.h"
#include "usb_descriptor.h"
#include "via.h"
#include "takt_trackball.h"

// VIA custom channel 0. Keep these IDs in sync with takt11800.json.
enum trackball_value {
    id_takt_speed = 1,
    id_takt_scroll_h,
    id_takt_scroll_v,
    id_takt_invert_h,
    id_takt_invert_v,
    id_takt_reset,
    id_takt_left,
    id_takt_right,
    id_takt_both,
    id_takt_scroll_button,
};

// Use the existing user and keyboard EEPROM words so VIA keymaps don't move.
// Left and right occupy the keyboard word. The high bit of the user word
// distinguishes this format from the original sensitivity-only settings.
typedef union {
    uint32_t raw;
    struct {
        uint32_t speed : 4;
        uint32_t scroll_h : 5;
        uint32_t scroll_v : 5;
        uint32_t invert_h : 1;
        uint32_t invert_v : 1;
        uint32_t scroll_button : 2;
        uint32_t both : 13; // Basic and modified keycodes through QK_MODS_MAX.
        uint32_t has_buttons : 1;
    };
} saved_settings_t;

_Static_assert(sizeof(saved_settings_t) == sizeof(uint32_t), "Trackball settings must fit in user EEPROM");

enum { SCROLL_MAX = TAKT_SCROLL_MAX, DEFAULT_SCROLL_SPEED = 3 };

// Supported right-button keycodes end at bit 28 of the keyboard word. The
// three bits above record the scales of the saved speeds.
#define SPEED_VERSION_MASK (7UL << 29)
// VIA scroll speeds run from slow to fast. Pointer speed is a whole multiple.
#define SPEED_VERSION_SCROLL (6UL << 29)
// Pointer speed counts half steps.
#define SPEED_VERSION_CURRENT (7UL << 29)
// Highest whole-number pointer speed before the half-step scale.
#define OLD_SPEED_MAX 10

static const takt_trackball_config_t defaults = {
    .speed = 14,
    .scroll_h = SCROLL_MAX + 1 - DEFAULT_SCROLL_SPEED,
    .scroll_v = SCROLL_MAX + 1 - DEFAULT_SCROLL_SPEED,
    .left = MS_BTN1, .right = MS_BTN2, .both = MS_BTN3, .scroll_button = TAKT_RIGHT,
};
takt_trackball_config_t takt_trackball;

// VIA sends SET followed by SAVE. Wait for the save reply and a quiet
// interval before asking VIA to read back only the changed controls.
static uint16_t refresh_ids;
static bool     refresh_ready;
static uint32_t last_command;

void housekeeping_task_kb(void) {
    if (!refresh_ids || !refresh_ready || timer_elapsed32(last_command) < 150) return;

    // UI_SYNC_REQUEST v1, targeted channel/value pairs.
    uint8_t report[RAW_EPSIZE] = {0x16, 0x01, 0x01, 0};
    for (uint8_t id = id_takt_speed; id <= id_takt_scroll_button; ++id) {
        if (refresh_ids & (1u << id)) {
            uint8_t offset = 4 + 2 * report[3]++;
            report[offset] = id_custom_channel;
            report[offset + 1] = id;
        }
    }
    refresh_ids = 0;
    raw_hid_send(report, sizeof(report));
}

static void restore_defaults(void) {
    if (takt_trackball.speed != defaults.speed) refresh_ids |= 1u << id_takt_speed;
    if (takt_trackball.scroll_h != defaults.scroll_h) refresh_ids |= 1u << id_takt_scroll_h;
    if (takt_trackball.scroll_v != defaults.scroll_v) refresh_ids |= 1u << id_takt_scroll_v;
    if (takt_trackball.invert_h != defaults.invert_h) refresh_ids |= 1u << id_takt_invert_h;
    if (takt_trackball.invert_v != defaults.invert_v) refresh_ids |= 1u << id_takt_invert_v;
    if (takt_trackball.left != defaults.left) refresh_ids |= 1u << id_takt_left;
    if (takt_trackball.right != defaults.right) refresh_ids |= 1u << id_takt_right;
    if (takt_trackball.both != defaults.both) refresh_ids |= 1u << id_takt_both;
    if (takt_trackball.scroll_button != defaults.scroll_button) refresh_ids |= 1u << id_takt_scroll_button;
    takt_trackball = defaults;
    refresh_ready = false;
}

static bool valid_action(uint16_t code) {
    if (IS_QK_MODS(code)) return IS_BASIC_KEYCODE((uint8_t)code);
    return code == KC_NO || IS_MOUSEKEY_BUTTON(code) || IS_BASIC_KEYCODE(code) ||
           IS_MODIFIER_KEYCODE(code) || IS_CONSUMER_KEYCODE(code);
}

static bool valid_settings(takt_trackball_config_t config) {
    return config.speed >= 1 && config.speed <= TAKT_SPEED_MAX &&
           config.scroll_h >= 1 && config.scroll_h <= SCROLL_MAX &&
           config.scroll_v >= 1 && config.scroll_v <= SCROLL_MAX &&
           config.invert_h <= 1 && config.invert_v <= 1 && config.scroll_button <= TAKT_RIGHT &&
           valid_action(config.left) && valid_action(config.right) && valid_action(config.both);
}

static void save_settings(void);

void via_init_kb(void) {
    saved_settings_t saved = {.raw = eeconfig_read_user()};
    takt_trackball_config_t config = defaults;
    uint32_t version = 0;
    if (saved.has_buttons) {
        uint32_t buttons     = eeconfig_read_kb();
        version              = buttons & SPEED_VERSION_MASK;
        config.left          = (uint16_t)buttons;
        config.right         = (buttons & ~SPEED_VERSION_MASK) >> 16;
        config.both          = saved.both;
        config.scroll_button = saved.scroll_button;
        config.speed         = saved.speed;
        config.scroll_h      = saved.scroll_h;
        config.scroll_v      = saved.scroll_v;
        config.invert_h      = saved.invert_h;
        config.invert_v      = saved.invert_v;
    } else {
        config.speed    = saved.raw;
        config.scroll_h = saved.raw >> 8;
        config.scroll_v = saved.raw >> 16;
        config.invert_h = (saved.raw >> 24) & 1;
        config.invert_v = saved.raw >> 25;
    }
    bool current_speeds = version == SPEED_VERSION_CURRENT;
    if (!current_speeds) {
        // Keep the saved pointer speed. 1x-7x become 2-14 half steps,
        // and 8x-10x become the new 7.5x maximum. Larger values are invalid.
        if (config.speed > OLD_SPEED_MAX) {
            config.speed = 0;
        } else if (config.speed * 2 > TAKT_SPEED_MAX) {
            config.speed = TAKT_SPEED_MAX;
        } else {
            config.speed *= 2;
        }
    }
    if (!valid_settings(config)) {
        takt_trackball = defaults;
        return;
    }
    takt_trackball = config;
    if (!current_speeds) {
        if (version != SPEED_VERSION_SCROLL) {
            // Move only axes at the old minimum one step right. Keep any
            // custom scroll speeds unchanged.
            if (config.scroll_h == SCROLL_MAX) takt_trackball.scroll_h = SCROLL_MAX - 1;
            if (config.scroll_v == SCROLL_MAX) takt_trackball.scroll_v = SCROLL_MAX - 1;
        }
        save_settings();
    }
}

static void save_settings(void) {
    saved_settings_t saved = {
        .speed = takt_trackball.speed, .scroll_h = takt_trackball.scroll_h, .scroll_v = takt_trackball.scroll_v,
        .invert_h = takt_trackball.invert_h, .invert_v = takt_trackball.invert_v,
        .scroll_button = takt_trackball.scroll_button, .both = takt_trackball.both, .has_buttons = 1,
    };
    eeconfig_update_kb(SPEED_VERSION_CURRENT | takt_trackball.left | ((uint32_t)takt_trackball.right << 16));
    eeconfig_update_user(saved.raw);
}

void via_custom_value_command_kb(uint8_t *data, uint8_t length) {
    if (!length) return;
    if (length < 2 || data[1] != id_custom_channel) {
        data[0] = id_unhandled;
        return;
    }

    last_command = timer_read32();
    // VIA sends one save after a burst of slider changes.
    if (data[0] == id_custom_save) {
        save_settings();
        last_command = timer_read32();
        refresh_ready = true;
        return;
    }
    if (length < 4 || (data[0] != id_custom_get_value && data[0] != id_custom_set_value)) {
        data[0] = id_unhandled;
        return;
    }

    takt_trackball_config_t next = takt_trackball;
    bool set = data[0] == id_custom_set_value;
    if (data[2] == id_takt_reset) {
        if (!set) {
            data[3] = 0;
        } else if (data[3] == 1) {
            restore_defaults();
        } else {
            data[0] = id_unhandled;
        }
        return;
    }

    uint8_t  *setting = NULL;
    uint16_t *keycode = NULL;
    switch (data[2]) {
        case id_takt_speed:         setting = &next.speed; break;
        case id_takt_scroll_h:      setting = &next.scroll_h; break;
        case id_takt_scroll_v:      setting = &next.scroll_v; break;
        case id_takt_invert_h:      setting = &next.invert_h; break;
        case id_takt_invert_v:      setting = &next.invert_v; break;
        case id_takt_scroll_button: setting = &next.scroll_button; break;
        case id_takt_left:          keycode = &next.left; break;
        case id_takt_right:         keycode = &next.right; break;
        case id_takt_both:          keycode = &next.both; break;
        default: data[0] = id_unhandled; return;
    }
    if (keycode) {
        // VIA key pickers transfer the high byte first.
        if (length < 5) {
            data[0] = id_unhandled;
            return;
        }
        if (set) {
            *keycode = ((uint16_t)data[3] << 8) | data[4];
        } else {
            data[3] = *keycode >> 8;
            data[4] = *keycode;
        }
    } else if (data[2] == id_takt_scroll_h || data[2] == id_takt_scroll_v) {
        // Reverse the 1–20 scale only at the VIA boundary. EEPROM and the
        // wheel calculation still use divisors, preserving existing speeds.
        if (set) {
            if (data[3] < 1 || data[3] > SCROLL_MAX) {
                data[0] = id_unhandled;
                return;
            }
            *setting = SCROLL_MAX + 1 - data[3];
        } else {
            data[3] = SCROLL_MAX + 1 - *setting;
        }
    } else if (set) {
        *setting = data[3];
    } else {
        data[3] = *setting;
    }
    if (set) {
        if (valid_settings(next)) takt_trackball = next;
        else data[0] = id_unhandled;
    }
}
