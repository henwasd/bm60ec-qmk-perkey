/* Copyright 2026 BM60EC Rev1 Per-Key RGB Keymap
 *
 * GPL-2.0-or-later
 *
 * Persistent per-key RGB (63 switches + 6 underglow LEDs = 69 LEDs)
 * exposed over VIA custom channel 0 for OpenMouse / VIA v3.
 */
#include QMK_KEYBOARD_H

#define BM60_LED_COUNT 69
#define BM60_KEY_LED_COUNT 63
#define BM60_MASK_BYTES 9 /* ceil(69 / 8) */
#define BM60_CFG_MAGIC 0xB6
#define BM60_CFG_VERSION 1

typedef struct {
    uint8_t magic;
    uint8_t version;
    uint8_t per_key_enabled;
    uint8_t underglow_enabled;
    uint8_t hue[BM60_LED_COUNT];
    uint8_t sat[BM60_LED_COUNT];
    uint8_t on_mask[BM60_MASK_BYTES];
} bm60_perkey_cfg_t;

_Static_assert(sizeof(bm60_perkey_cfg_t) <= VIA_EEPROM_CUSTOM_CONFIG_SIZE,
               "bm60_perkey_cfg_t exceeds VIA_EEPROM_CUSTOM_CONFIG_SIZE");

static bm60_perkey_cfg_t cfg;
static uint8_t ui_row_select = 0; /* RAM-only row selector (0..5) */
static bool cfg_dirty = false;

enum bm60_custom_value_id {
    id_bm60_perkey_enable    = 1,
    id_bm60_underglow_enable = 2,
    id_bm60_row_select       = 3,
    id_bm60_copy_global      = 4,
    id_bm60_all_on           = 5,
    id_bm60_led_color        = 10,
    id_bm60_led_enable       = 11,
};

static inline bool bm60_led_is_on(uint8_t idx) {
    return (cfg.on_mask[idx >> 3] >> (idx & 7)) & 1;
}

static inline void bm60_led_set_on(uint8_t idx, bool on) {
    if (on) {
        cfg.on_mask[idx >> 3] |= (uint8_t)(1U << (idx & 7));
    } else {
        cfg.on_mask[idx >> 3] &= (uint8_t)~(1U << (idx & 7));
    }
}

static void bm60_cfg_set_defaults(void) {
    uint8_t h = rgb_matrix_get_hue();
    uint8_t s = rgb_matrix_get_sat();
    cfg.magic = BM60_CFG_MAGIC;
    cfg.version = BM60_CFG_VERSION;
    cfg.per_key_enabled = 0;
    cfg.underglow_enabled = 1;
    for (uint8_t i = 0; i < BM60_MASK_BYTES; i++) {
        cfg.on_mask[i] = 0xFF;
    }
    for (uint8_t i = 0; i < BM60_LED_COUNT; i++) {
        cfg.hue[i] = h;
        cfg.sat[i] = s;
    }
    cfg_dirty = false;
}

static void bm60_cfg_save(void) {
    via_update_custom_config(&cfg, 0, sizeof(cfg));
    cfg_dirty = false;
}

void keyboard_post_init_user(void) {
    via_read_custom_config(&cfg, 0, sizeof(cfg));
    if (cfg.magic != BM60_CFG_MAGIC || cfg.version != BM60_CFG_VERSION) {
        bm60_cfg_set_defaults();
        bm60_cfg_save();
    }
}

void eeconfig_init_user(void) {
    bm60_cfg_set_defaults();
    bm60_cfg_save();
}

bool rgb_matrix_indicators_advanced_user(uint8_t led_min, uint8_t led_max) {
    if (!rgb_matrix_is_enabled()) {
        return false;
    }
    uint8_t v = rgb_matrix_get_val();
    for (uint8_t i = led_min; i < led_max; i++) {
        if (i >= BM60_LED_COUNT) {
            continue;
        }
        if (i >= BM60_KEY_LED_COUNT && !cfg.underglow_enabled) {
            rgb_matrix_set_color(i, 0, 0, 0);
            continue;
        }
        if (cfg.per_key_enabled) {
            if (!bm60_led_is_on(i)) {
                rgb_matrix_set_color(i, 0, 0, 0);
            } else {
                HSV hsv = { .h = cfg.hue[i], .s = cfg.sat[i], .v = v };
                RGB rgb = hsv_to_rgb(hsv);
                rgb_matrix_set_color(i, rgb.r, rgb.g, rgb.b);
            }
        }
    }
    /* Return true so rev1.c's Caps Lock white indicator (LED 28) still runs. */
    return true;
}

static void bm60_custom_get_value(uint8_t *command_id, uint8_t *data) {
    /* data = [value_id, ...] */
    switch (data[0]) {
        case id_bm60_perkey_enable:
            data[1] = cfg.per_key_enabled;
            break;
        case id_bm60_underglow_enable:
            data[1] = cfg.underglow_enabled;
            break;
        case id_bm60_row_select:
            data[1] = ui_row_select;
            break;
        case id_bm60_copy_global:
        case id_bm60_all_on:
            data[1] = 0;
            break;
        case id_bm60_led_color: {
            uint8_t led = data[1];
            if (led >= BM60_LED_COUNT) {
                *command_id = id_unhandled;
                return;
            }
            data[2] = cfg.hue[led];
            data[3] = cfg.sat[led];
            break;
        }
        case id_bm60_led_enable: {
            uint8_t led = data[1];
            if (led >= BM60_LED_COUNT) {
                *command_id = id_unhandled;
                return;
            }
            data[2] = bm60_led_is_on(led) ? 1 : 0;
            break;
        }
        default:
            *command_id = id_unhandled;
            break;
    }
}

static void bm60_custom_set_value(uint8_t *command_id, uint8_t *data) {
    /* data = [value_id, ...] */
    switch (data[0]) {
        case id_bm60_perkey_enable:
            cfg.per_key_enabled = data[1] ? 1 : 0;
            cfg_dirty = true;
            break;
        case id_bm60_underglow_enable:
            cfg.underglow_enabled = data[1] ? 1 : 0;
            cfg_dirty = true;
            break;
        case id_bm60_row_select:
            ui_row_select = data[1] <= 5 ? data[1] : 0;
            /* RAM-only: do not mark cfg_dirty */
            break;
        case id_bm60_copy_global: {
            uint8_t h = rgb_matrix_get_hue();
            uint8_t s = rgb_matrix_get_sat();
            for (uint8_t i = 0; i < BM60_LED_COUNT; i++) {
                cfg.hue[i] = h;
                cfg.sat[i] = s;
            }
            bm60_cfg_save();
            break;
        }
        case id_bm60_all_on:
            for (uint8_t i = 0; i < BM60_MASK_BYTES; i++) {
                cfg.on_mask[i] = 0xFF;
            }
            bm60_cfg_save();
            break;
        case id_bm60_led_color: {
            uint8_t led = data[1];
            if (led >= BM60_LED_COUNT) {
                *command_id = id_unhandled;
                return;
            }
            cfg.hue[led] = data[2];
            cfg.sat[led] = data[3];
            cfg_dirty = true;
            break;
        }
        case id_bm60_led_enable: {
            uint8_t led = data[1];
            if (led >= BM60_LED_COUNT) {
                *command_id = id_unhandled;
                return;
            }
            bm60_led_set_on(led, data[2] != 0);
            cfg_dirty = true;
            break;
        }
        default:
            *command_id = id_unhandled;
            break;
    }
}

void via_custom_value_command_kb(uint8_t *data, uint8_t length) {
    /* data = [command_id, channel_id, value_id, value_data...] */
    uint8_t *command_id = &(data[0]);
    uint8_t *channel_id = &(data[1]);
    uint8_t *value_id_and_data = &(data[2]);

    if (*channel_id != id_custom_channel) {
        *command_id = id_unhandled;
        return;
    }

    switch (*command_id) {
        case id_custom_get_value:
            bm60_custom_get_value(command_id, value_id_and_data);
            break;
        case id_custom_set_value:
            bm60_custom_set_value(command_id, value_id_and_data);
            break;
        case id_custom_save:
            if (cfg_dirty) {
                bm60_cfg_save();
            }
            break;
        default:
            *command_id = id_unhandled;
            break;
    }
}

/* Keymaps matching user's backed-up BM60HSRGB_EC Rev1 layout (66 entries in LAYOUT). */
const uint16_t PROGMEM keymaps[][MATRIX_ROWS][MATRIX_COLS] = {
    [0] = LAYOUT(
        KC_ESC,  KC_1,    KC_2,    KC_3,    KC_4,    KC_5,    KC_6,    KC_7,    KC_8,    KC_9,    KC_0,    KC_MINS, KC_EQL,  KC_BSPC, KC_MUTE, KC_NO,   KC_NO,
        KC_TAB,      KC_Q,    KC_W,    KC_E,    KC_R,    KC_T,    KC_Y,    KC_U,    KC_I,    KC_O,    KC_P,    KC_LBRC, KC_RBRC, KC_BSLS,
        MO(2),         KC_A,    KC_S,    KC_D,    KC_F,    KC_G,    KC_H,    KC_J,    KC_K,    KC_L,    KC_SCLN, KC_QUOT, KC_ENT,
        KC_LSFT,            KC_Z,    KC_X,    KC_C,    KC_V,    KC_B,    KC_N,    KC_M,    KC_COMM, KC_DOT,  KC_RSFT,        KC_UP,   KC_SLSH,
        KC_LCTL,   KC_LGUI,   KC_LALT,                       KC_SPC,                              MO(1),   KC_RALT, KC_LEFT, KC_DOWN, KC_RGHT
    ),
    [1] = LAYOUT(
        KC_ESC,  KC_F1,   KC_F2,   KC_F3,   KC_F4,   KC_F5,   KC_F6,   KC_F7,   KC_F8,   KC_F9,   KC_F10,  KC_F11,  KC_F12,  KC_DEL,  KC_MPLY, KC_NO,   KC_NO,
        KC_GRV,      RM_TOGG, RM_NEXT, RM_HUEU, RM_HUED, RM_SATU, RM_SATD, RM_VALU, RM_VALD, _______, KC_PSCR, _______, _______, KC_INS,
        KC_CAPS,       KC_MPRV, KC_MPLY, KC_MNXT, _______, KC_INS,  KC_HOME, KC_PGDN, KC_PGUP, KC_END,  _______, _______, _______,
        _______,            KC_VOLD, KC_MUTE, KC_VOLU, _______, _______, _______, _______, _______, _______, _______,        KC_PGUP, _______,
        QK_BOOT,   _______,   TG(3),                         KC_PAUS,                             _______, KC_APP,  KC_HOME, KC_PGDN, KC_END
    ),
    [2] = LAYOUT(
        KC_ESC,  KC_F1,   KC_F2,   KC_F3,   KC_F4,   KC_F5,   KC_F6,   KC_F7,   KC_F8,   KC_F9,   KC_F10,  KC_F11,  KC_F12,  KC_DEL,  KC_MPLY, KC_NO,   KC_NO,
        KC_GRV,      KC_PSCR, _______, _______, _______, _______, _______, _______, _______, KC_PSCR, _______, _______, _______, _______,
        _______,       KC_MPRV, KC_MPLY, KC_MNXT, _______, KC_INS,  KC_HOME, KC_PGDN, KC_PGUP, KC_END,  _______, _______, _______,
        _______,            KC_VOLD, KC_MUTE, KC_VOLU, _______, _______, _______, _______, _______, _______, _______,        KC_PGUP, _______,
        _______,   QK_MACRO_0, KC_SCRL,                      KC_PAUS,                             _______, KC_APP,  KC_HOME, KC_PGDN, KC_END
    ),
    [3] = LAYOUT(
        _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, KC_NO,   KC_NO,
        _______,     _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______,
        _______,       _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______, _______,
        _______,            _______, _______, _______, _______, _______, _______, _______, _______, _______, _______,        _______, _______,
        _______,   _______,   _______,                       _______,                             _______, _______, _______, _______, _______
    ),
};

#if defined(ENCODER_MAP_ENABLE)
const uint16_t PROGMEM encoder_map[][NUM_ENCODERS][NUM_DIRECTIONS] = {
    [0] = { ENCODER_CCW_CW(KC_VOLD, KC_VOLU) },
    [1] = { ENCODER_CCW_CW(KC_MPRV, KC_MNXT) },
    [2] = { ENCODER_CCW_CW(KC_MPRV, KC_MNXT) },
    [3] = { ENCODER_CCW_CW(_______, _______) },
};
#endif
