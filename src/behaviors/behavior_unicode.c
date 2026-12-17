/*
 * Copyright (c) 2025 The ZMK Contributors
 *
 * SPDX-License-Identifier: MIT
 */

#define DT_DRV_COMPAT zmk_behavior_unicode

#include <drivers/behavior.h>
#include <zephyr/device.h>
#include <zephyr/logging/log.h>
#include <zmk/behavior.h>
#include <zmk/behavior_queue.h>
#include <zmk/hid.h>
#include <zmk/keys.h>

#include <zmk-unicode/unicode.h>

// punctuation
#define UC_CP_LPDAQM 0x00AB  // « = ‹+‹
#define UC_CP_RPDAQM 0x00BB  // » = ›+›
#define UC_CP_SLPAQM 0x2039  // ‹
#define UC_CP_SRPAQM 0x203A  // ›

// variation selectors
#define UC_CP_VS_1   0xFE00  // VS 1

// letters with variant forms in some Shavian fonts
#define UC_CP_KICK   0x10452 // 𐑒 (VS 1 → loCH)
#define UC_CP_GAG    0x1045C // 𐑜 (VS 1 → arGH)
#define UC_CP_WOE    0x10462 // 𐑢 (VS 1 → WHich)
#define UC_CP_LOLL   0x10464 // 𐑤 (VS 1 → LLan)

// components of the compound Shavian letters
#define UC_CP_YEA    0x10458 // 𐑘
#define UC_CP_IF     0x10466 // 𐑦
#define UC_CP_ADO    0x10469 // 𐑩
#define UC_CP_AH     0x1046D // 𐑭
#define UC_CP_ROAR   0x1046E // 𐑮
#define UC_CP_AGE    0x10471 // 𐑱
#define UC_CP_UP     0x10473 // 𐑳
#define UC_CP_OOZE   0x10475 // 𐑵
#define UC_CP_AWE    0x10477 // 𐑷

// the compound Shavian letters
#define UC_CP_ARE    0x10478 // 𐑸 = 𐑭+𐑮
#define UC_CP_OR     0x10479 // 𐑹 = 𐑷+𐑮
#define UC_CP_AIR    0x1047A // 𐑺 = 𐑱+𐑮 (VS 1 → OEUvre)
#define UC_CP_ERR    0x1047B // 𐑻 = 𐑳+𐑮 (VS 1 → yEAH)
#define UC_CP_ARRAY  0x1047C // 𐑼 = 𐑩+𐑮
#define UC_CP_EAR    0x1047D // 𐑽 = 𐑾+𐑮 (= 𐑦+𐑩+𐑮)
#define UC_CP_IAN    0x1047E // 𐑾 = 𐑦+𐑩
#define UC_CP_YEW    0x1047F // 𐑿 = 𐑘+𐑵

LOG_MODULE_DECLARE(zmk, CONFIG_ZMK_LOG_LEVEL);

#if DT_HAS_COMPAT_STATUS_OKAY(DT_DRV_COMPAT)

const struct behavior_unicode_config_t behavior_unicode_config = {
    .default_mode = DT_INST_PROP(0, default_mode),
    .minimum_length = DT_INST_PROP(0, minimum_length),
    .macos_key = DT_INST_PROP_OR(0, macos_key, LALT),
    .linux_key = DT_INST_PROP_OR(0, linux_key, LC(LS(U))),
    .linux_alt_key = DT_INST_PROP_OR(0, linux_alt_key, LC(LSHFT)),
    .win_compose_key = DT_INST_PROP_OR(0, win_compose_key, RALT),
};

struct behavior_unicode_data_t behavior_unicode_data = {};

static zmk_mod_flags_t get_explicit_mods_flag(zmk_key_t key) {
    uint16_t keycode = ZMK_HID_USAGE_ID(key);
    uint8_t page = ZMK_HID_USAGE_PAGE(key);

    if (!is_mod(page, keycode)) {
        return 0x00;
    }

    switch (keycode) {
    case HID_USAGE_KEY_KEYBOARD_LEFTCONTROL:
        return MOD_LCTL;
    case HID_USAGE_KEY_KEYBOARD_LEFTSHIFT:
        return MOD_LSFT;
    case HID_USAGE_KEY_KEYBOARD_LEFTALT:
        return MOD_LALT;
    case HID_USAGE_KEY_KEYBOARD_LEFT_GUI:
        return MOD_LGUI;
    case HID_USAGE_KEY_KEYBOARD_RIGHTCONTROL:
        return MOD_RCTL;
    case HID_USAGE_KEY_KEYBOARD_RIGHTSHIFT:
        return MOD_RSFT;
    case HID_USAGE_KEY_KEYBOARD_RIGHTALT:
        return MOD_RALT;
    case HID_USAGE_KEY_KEYBOARD_RIGHT_GUI:
        return MOD_RGUI;
    default:
        LOG_WRN("Failed to extract mod flag from 0x%08X", key);
        return 0x00;
    }
}

static zmk_mod_flags_t get_mod_flags(zmk_key_t key) {
    zmk_mod_flags_t implicit_mods = SELECT_MODS(key);
    zmk_mod_flags_t explicit_mods = get_explicit_mods_flag(key);
    return implicit_mods | explicit_mods;
}

void queue_mask_mods(const struct zmk_behavior_binding_event *event,
                     struct zmk_behavior_binding *binding, zmk_mod_flags_t mods) {
    *binding = (struct zmk_behavior_binding){.behavior_dev = "mask_mods", .param1 = mods};
    zmk_behavior_queue_add(event, *binding, true, 0);
    zmk_behavior_queue_add(event, *binding, false, 0);
}

void queue_key_press(const struct zmk_behavior_binding_event *event,
                     struct zmk_behavior_binding *binding, zmk_key_t key) {
    *binding = (struct zmk_behavior_binding){.behavior_dev = "key_press", .param1 = key};
    zmk_behavior_queue_add(event, *binding, true, CONFIG_ZMK_UNICODE_TAP_MS);
}

void queue_key_release(const struct zmk_behavior_binding_event *event,
                       struct zmk_behavior_binding *binding, zmk_key_t key) {
    *binding = (struct zmk_behavior_binding){.behavior_dev = "key_press", .param1 = key};
    zmk_behavior_queue_add(event, *binding, false, CONFIG_ZMK_UNICODE_WAIT_MS);
}

void queue_key_tap(const struct zmk_behavior_binding_event *event,
                   struct zmk_behavior_binding *binding, zmk_key_t key) {
    struct behavior_unicode_data_t *data = &behavior_unicode_data;

    // Temporarily unmask key if it is an explicit mod. No need to unmask
    // implicit mods as they are always exempted from masking.
    zmk_mod_flags_t mods = get_explicit_mods_flag(key);
    if (mods != 0x00) {
        queue_mask_mods(event, binding, data->mod_mask & ~mods);
    }

    queue_key_press(event, binding, key);
    queue_key_release(event, binding, key);

    if (mods != 0x00) {
        queue_mask_mods(event, binding, data->mod_mask);
    }
}

void queue_backspace_tap(const struct zmk_behavior_binding_event *event,
                         struct zmk_behavior_binding *binding) {
    struct behavior_unicode_data_t *data = &behavior_unicode_data;

    // Temporarily mask *all* mods during backspace.
    if (data->mod_mask != ALL_MODS) {
        queue_mask_mods(event, binding, ALL_MODS);
    }

    queue_key_press(event, binding, BACKSPACE);
    queue_key_release(event, binding, BACKSPACE);

    if (data->mod_mask != ALL_MODS) {
        queue_mask_mods(event, binding, data->mod_mask);
    }
}

void unicode_input_start(const struct zmk_behavior_binding_event *event) {
    const struct behavior_unicode_config_t *cfg = &behavior_unicode_config;
    struct behavior_unicode_data_t *data = &behavior_unicode_data;
    struct zmk_behavior_binding binding;

    switch (data->mode) {
    case UC_MODE_MACOS:
        queue_key_press(event, &binding, cfg->macos_key);
        break;
    case UC_MODE_LINUX:
        queue_key_tap(event, &binding, cfg->linux_key);
        break;
    case UC_MODE_LINUX_ALT:
        queue_key_press(event, &binding, cfg->linux_alt_key);
        queue_key_tap(event, &binding, U);
        break;
    case UC_MODE_WIN_COMPOSE:
        queue_key_tap(event, &binding, cfg->win_compose_key);
        queue_key_tap(event, &binding, U);
        break;
    case UC_MODE_WIN_ALT:
        queue_key_press(event, &binding, LALT);
        queue_key_tap(event, &binding, KP_PLUS);
        break;
    case UC_MODE_EMACS:
        queue_key_tap(event, &binding, LC(X));
        queue_key_tap(event, &binding, N8);
        queue_key_tap(event, &binding, RET);
        break;
    default:
        LOG_WRN("Unknown input_mode %d", data->mode);
        break;
    }
}

void unicode_input_stop(const struct zmk_behavior_binding_event *event) {
    const struct behavior_unicode_config_t *cfg = &behavior_unicode_config;
    struct behavior_unicode_data_t *data = &behavior_unicode_data;
    struct zmk_behavior_binding binding;

    switch (data->mode) {
    case UC_MODE_MACOS:
        queue_key_release(event, &binding, cfg->macos_key);
        break;
    case UC_MODE_LINUX:
        queue_key_tap(event, &binding, SPACE);
        break;
    case UC_MODE_LINUX_ALT:
        queue_key_tap(event, &binding, SPACE);
        queue_key_release(event, &binding, cfg->linux_alt_key);
        break;
    case UC_MODE_WIN_COMPOSE:
        queue_key_tap(event, &binding, RET);
        break;
    case UC_MODE_WIN_ALT:
        queue_key_release(event, &binding, LALT);
        break;
    case UC_MODE_EMACS:
        queue_key_tap(event, &binding, RET);
        break;
    default:
        LOG_WRN("Unknown input_mode %d", data->mode);
        break;
    }
}

static uint8_t get_hexdigit(const uc_cp_t codepoint, int i) { return (codepoint >> 4 * i) & 0xf; }

void send_hexdigit(const struct zmk_behavior_binding_event *event,
                   struct zmk_behavior_binding *binding, const uint8_t hexdigit) {
    if (hexdigit < 0x0 || hexdigit > 0xf) {
        LOG_WRN("Failed to map hexdigit 0x%X to a behavior binding", hexdigit);
    }
    *binding =
        (struct zmk_behavior_binding){.behavior_dev = "key_press", .param1 = hex_to_key[hexdigit]};
    zmk_behavior_queue_add(event, *binding, true, CONFIG_ZMK_UNICODE_TAP_MS);
    zmk_behavior_queue_add(event, *binding, false, CONFIG_ZMK_UNICODE_WAIT_MS);
}

void unicode_input_sequence(const struct zmk_behavior_binding_event *event,
                            const uc_cp_t codepoint) {
    const struct behavior_unicode_config_t *cfg = &behavior_unicode_config;
    struct zmk_behavior_binding binding;

    // Send up to 6 hexdigits, the maximum supported by UTF-16.
    int i = 5;
    for (; i >= cfg->minimum_length; i--) {
        if (get_hexdigit(codepoint, i)) {
            break;
        }
    }
    for (; i >= 0; i--) {
        send_hexdigit(event, &binding, get_hexdigit(codepoint, i));
    }
}

void unicode_input(const struct zmk_behavior_binding_event *event,
                   struct zmk_behavior_binding *binding,
                   const uc_cp_t codepoint) {
    struct behavior_unicode_data_t *data = &behavior_unicode_data;

    unicode_input_start(event);
    if (data->mode == UC_MODE_MACOS && codepoint > 0xFFFF) {
        // macOS only takes code points beyond the BMP as UTF-16 surrogate pairs.
        unicode_input_sequence(event, 0xD800 + ((codepoint - 0x10000) >> 10));
        unicode_input_sequence(event, 0xDC00 + ((codepoint - 0x10000) & 0x3FF));
    } else {
        unicode_input_sequence(event, codepoint);
    }
    unicode_input_stop(event);
    data->previous_codepoint = codepoint;
}

void shaw_jafl_process_variation_selector_1(const struct zmk_behavior_binding_event *event,
                                            struct zmk_behavior_binding *binding) {
    struct behavior_unicode_data_t *data = &behavior_unicode_data;

    // If the last codepoint entered was a compound Shavian letter (other
    // than air or err), then replace it with its component letters.
    switch (data->previous_codepoint) {
        case UC_CP_ARE:
            queue_backspace_tap(event, binding);
            unicode_input(event, binding, UC_CP_AH);
            unicode_input(event, binding, UC_CP_ROAR);
            break;
        case UC_CP_OR:
            queue_backspace_tap(event, binding);
            unicode_input(event, binding, UC_CP_AWE);
            unicode_input(event, binding, UC_CP_ROAR);
            break;
        case UC_CP_ARRAY:
            queue_backspace_tap(event, binding);
            unicode_input(event, binding, UC_CP_ADO);
            unicode_input(event, binding, UC_CP_ROAR);
            break;
        case UC_CP_EAR:
            queue_backspace_tap(event, binding);
            unicode_input(event, binding, UC_CP_IF);
            unicode_input(event, binding, UC_CP_ADO);
            unicode_input(event, binding, UC_CP_ROAR);
            break;
        case UC_CP_IAN:
            queue_backspace_tap(event, binding);
            unicode_input(event, binding, UC_CP_IF);
            unicode_input(event, binding, UC_CP_ADO);
            break;
        case UC_CP_YEW:
            queue_backspace_tap(event, binding);
            unicode_input(event, binding, UC_CP_YEA);
            unicode_input(event, binding, UC_CP_OOZE);
            break;
        case UC_CP_KICK:
        case UC_CP_GAG:
        case UC_CP_WOE:
        case UC_CP_LOLL:
        case UC_CP_AIR:
        case UC_CP_ERR:
            // In certain fonts this modifies the appearance of the preceding
            // character, giving access to the six Extended Shavian glyphs,
            // which are not in Unicode.
            unicode_input(event, binding, UC_CP_VS_1);
            break;
        default:
            // Do nothing, to avoid inserting unintended variation selectors.
            break;
    }
}

void shaw_jafl_process_input(const struct zmk_behavior_binding_event *event,
                             struct zmk_behavior_binding *binding,
                             const uc_cp_t codepoint) {
    if (codepoint == UC_CP_VS_1) {
        shaw_jafl_process_variation_selector_1(event, binding);
        return;
    }

    struct behavior_unicode_data_t *data = &behavior_unicode_data;
    uc_cp_t replacement = 0;

    if (codepoint == UC_CP_SLPAQM && data->previous_codepoint == UC_CP_SLPAQM) {
        replacement = UC_CP_LPDAQM;
    } else if (codepoint == UC_CP_SRPAQM && data->previous_codepoint == UC_CP_SRPAQM) {
        replacement = UC_CP_RPDAQM;
    } else if (codepoint == UC_CP_ADO && !(zmk_hid_get_explicit_mods() & (MOD_LSFT|MOD_RSFT))) {
        if (data->previous_codepoint == UC_CP_IF) {
            replacement = UC_CP_IAN;
        }
    } else if (codepoint == UC_CP_OOZE && data->previous_codepoint == UC_CP_YEA) {
        replacement = UC_CP_YEW;
   } else if (codepoint == UC_CP_ROAR && !(zmk_hid_get_explicit_mods() & (MOD_LSFT|MOD_RSFT))) {
        switch (data->previous_codepoint) {
            case UC_CP_ADO:
                replacement = UC_CP_ARRAY;
                break;
             case UC_CP_AH:
                replacement = UC_CP_ARE;
                break;
            case UC_CP_AGE:
                replacement = UC_CP_AIR;
                break;
             case UC_CP_UP:
                replacement = UC_CP_ERR;
                break;
             case UC_CP_AWE:
                replacement = UC_CP_OR;
                break;
             case UC_CP_IAN:
                replacement = UC_CP_EAR;
                break;
        }
    }

    if (replacement == 0) {
        // enter the character as typed
        unicode_input(event, binding, codepoint);
    } else {
        queue_backspace_tap(event, binding);
        unicode_input(event, binding, replacement);
    }
}

void unicode_process_input(const struct zmk_behavior_binding_event *event,
                           const uc_cp_t codepoint) {
    const struct behavior_unicode_config_t *cfg = &behavior_unicode_config;
    struct behavior_unicode_data_t *data = &behavior_unicode_data;
    struct zmk_behavior_binding binding;

    if (codepoint == 0) {
        LOG_WRN("Code point is zero, aborting input");
        return;
    }
    if (data->mode < UC_MODE_MACOS || data->mode > UC_MODE_EMACS) {
        LOG_WRN("Unknown input_mode %d, aborting input", data->mode);
        return;
    }

    // Mask all mods except mods that need to be _held_ during input.
    data->mod_mask = ALL_MODS;
    switch (data->mode) {
    case UC_MODE_MACOS:
        data->mod_mask &= ~get_mod_flags(cfg->macos_key);
        break;
    case UC_MODE_LINUX_ALT:
        data->mod_mask &= ~get_mod_flags(cfg->linux_alt_key);
        break;
    case UC_MODE_WIN_ALT:
        data->mod_mask &= ~get_mod_flags(LALT);
        break;
    }

    LOG_DBG("input_mode %d codepoint 0x%06x masked_mods 0x%02X", data->mode, codepoint,
            data->mod_mask);

    queue_mask_mods(event, &binding, data->mod_mask);

    shaw_jafl_process_input(event, &binding, codepoint);

    queue_mask_mods(event, &binding, 0x00);
}

void unicode_input_system_set(struct behavior_unicode_data_t *data, int mode) {
    LOG_DBG("Set input_mode to %d", mode);
    data->mode = mode;
}

static int on_unicode_binding_pressed(struct zmk_behavior_binding *binding,
                                      struct zmk_behavior_binding_event event) {
    const struct device *dev = zmk_behavior_get_binding(binding->behavior_dev);

    // Select input mode.
    if (binding->param1 == UC_SELECT_INPUT_MODE) {
        unicode_input_system_set(dev->data, binding->param2);
        return ZMK_BEHAVIOR_OPAQUE;
    }

    // Process unicode input.
    bool shifted = (zmk_hid_get_explicit_mods() & (MOD_LSFT | MOD_RSFT)) != 0;
    if (shifted && binding->param2 != UC_NONE) {
        unicode_process_input(&event, binding->param2);
    } else {
        unicode_process_input(&event, binding->param1);
    }

    return ZMK_BEHAVIOR_OPAQUE;
}

static int on_unicode_binding_released(struct zmk_behavior_binding *binding,
                                       struct zmk_behavior_binding_event event) {
    return ZMK_BEHAVIOR_OPAQUE;
}

static const struct behavior_driver_api behavior_unicode_driver_api = {
    .binding_pressed = on_unicode_binding_pressed,
    .binding_released = on_unicode_binding_released,
};

static int behavior_unicode_init(const struct device *dev) {
    const struct behavior_unicode_config_t *cfg = dev->config;
    unicode_input_system_set(dev->data, cfg->default_mode);
    return 0;
}

BEHAVIOR_DT_INST_DEFINE(0, behavior_unicode_init, NULL, &behavior_unicode_data,
                        &behavior_unicode_config, POST_KERNEL, CONFIG_KERNEL_INIT_PRIORITY_DEFAULT,
                        &behavior_unicode_driver_api);

#endif /* DT_HAS_COMPAT_STATUS_OKAY(DT_DRV_COMPAT) */
