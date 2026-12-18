#include QMK_KEYBOARD_H

#define NUM_LAYERS     4
#define KNOB_HOLD_MS 300   // tempo di pressione per cambiare layer

// QK_KB_0 = primo "customKeycode" del JSON VIA (compare in VIA come "Knob !/L+")
enum custom_keycodes {
    KNOB_LYR = QK_KB_0,
};

// 4 layer (default VIA). Layer 1-3 trasparenti: configurabili da VIA.
const uint16_t PROGMEM keymaps[][MATRIX_ROWS][MATRIX_COLS] = {
    [0] = LAYOUT_numpad_3x4k(
        KC_H,    KC_F,    KC_E,    KC_ESC,  KNOB_LYR,
        KC_X,    KC_M,    KC_D,    KC_I,
        KC_1,    KC_2,    KC_3,    KC_ENT
    ),
    [1] = LAYOUT_numpad_3x4k(
        _______, _______, _______, _______, KNOB_LYR,
        _______, _______, _______, _______,
        _______, _______, _______, _______
    ),
    [2] = LAYOUT_numpad_3x4k(
        _______, _______, _______, _______, KNOB_LYR,
        _______, _______, _______, _______,
        _______, _______, _______, _______
    ),
    [3] = LAYOUT_numpad_3x4k(
        _______, _______, _______, _______, KNOB_LYR,
        _______, _______, _______, _______,
        _______, _______, _______, _______
    )
};

// Manopola: tocco breve = "!", tenuta = layer successivo (0->1->2->3->0)
static bool     knob_pressed = false;
static bool     knob_fired   = false;
static uint16_t knob_timer   = 0;

bool process_record_user(uint16_t keycode, keyrecord_t *record) {
    if (keycode == KNOB_LYR) {
        if (record->event.pressed) {
            knob_pressed = true;
            knob_fired   = false;
            knob_timer   = timer_read();
        } else {
            knob_pressed = false;
            if (!knob_fired) {
                tap_code16(S(KC_1));
            }
        }
        return false;
    }
    return true;
}

void matrix_scan_user(void) {
    if (knob_pressed && !knob_fired && timer_elapsed(knob_timer) >= KNOB_HOLD_MS) {
        knob_fired = true;
        uint8_t current = get_highest_layer(layer_state);
        layer_move((current + 1) % NUM_LAYERS);
    }
}

// Encoder rimappabile da VIA: { antiorario, orario }
#if defined(ENCODER_MAP_ENABLE)
const uint16_t PROGMEM encoder_map[][NUM_ENCODERS][NUM_DIRECTIONS] = {
    [0] = { ENCODER_CCW_CW(MS_WHLU, MS_WHLD) },
    [1] = { ENCODER_CCW_CW(_______, _______) },
    [2] = { ENCODER_CCW_CW(_______, _______) },
    [3] = { ENCODER_CCW_CW(_______, _______) }
};
#endif

#ifdef OLED_ENABLE
#include <stdio.h>
#include <string.h>
#include "dynamic_keymap.h"
#include "font9.h"

// ---------------------------------------------------------------------------
// Display OLED 128x64: intestazione "LAYER 0 1 2 3" (attivo in negativo)
// e tabella 4x3 con i tasti del layer corrente + colonna manopola.
// I tasti sono letti dalla memoria VIA: se li cambi in VIA il display si aggiorna.
// ---------------------------------------------------------------------------

#define OLED_W 128
#define OLED_H 64
static uint8_t fbuf[OLED_W * OLED_H / 8];   // stesso formato del buffer QMK (pagine da 8 righe)

static void px(int16_t x, int16_t y, bool on) {
    if (x < 0 || x >= OLED_W || y < 0 || y >= OLED_H) return;
    uint16_t i = x + (y / 8) * OLED_W;
    if (on) {
        fbuf[i] |= (1 << (y % 8));
    } else {
        fbuf[i] &= ~(1 << (y % 8));
    }
}
static void fill_rect(int16_t x, int16_t y, int16_t w, int16_t h, bool on) {
    for (int16_t j = 0; j < h; j++)
        for (int16_t k = 0; k < w; k++) px(x + k, y + j, on);
}
static void hline(int16_t x0, int16_t x1, int16_t y) {
    for (int16_t x = x0; x <= x1; x++) px(x, y, true);
}
static void vline(int16_t x, int16_t y0, int16_t y1) {
    for (int16_t y = y0; y <= y1; y++) px(x, y, true);
}

static uint8_t glyph_code(char ch) {
    uint8_t c = (uint8_t)ch & 0x7F;
    if (c >= 'a' && c <= 'z') c -= 32;
    return pgm_read_byte(&font9_width[c]) ? c : '?';
}
static int16_t text_w(const char *s) {
    int16_t w = 0, n = 0;
    for (; *s; s++, n++) w += pgm_read_byte(&font9_width[glyph_code(*s)]);
    return n ? w + n - 1 : 0;
}
static void draw_text(const char *s, int16_t x, int16_t y, bool on) {
    for (; *s; s++) {
        uint8_t  c   = glyph_code(*s);
        uint8_t  w   = pgm_read_byte(&font9_width[c]);
        uint16_t off = pgm_read_word(&font9_offset[c]);
        for (uint8_t col = 0; col < w; col++) {
            uint16_t bits = pgm_read_word(&font9_cols[off + col]);
            for (uint8_t r = 0; r < FONT9_HEIGHT; r++) {
                if (bits & (1 << r)) px(x + col, y + r, on);
            }
        }
        x += w + 1;
    }
}
static void draw_centered(const char *s, int16_t x, int16_t y, int16_t w, int16_t h, bool on) {
    if (!*s) return;
    draw_text(s, x + (w - text_w(s) + 1) / 2, y + (h - FONT9_HEIGHT) / 2, on);
}

// "TO"+layer -> "TO2" (layer > 9 -> "TO+", lo spazio e' di 3 caratteri)
static void layer_label(const char *prefix, uint8_t layer, char *out) {
    out[0] = prefix[0];
    out[1] = prefix[1];
    out[2] = layer <= 9 ? '0' + layer : '+';
    out[3] = 0;
}

// keycode -> etichetta breve (max 3 caratteri). out deve avere almeno 4 byte.
static void kc_label(uint16_t kc, char *out) {
    static const char shifted_digits[] = "!@#$%^&*()";
    out[0] = 0;
    if (kc == KC_NO) return;
    if (kc == KNOB_LYR) { strcpy(out, "!"); return; }
    if (kc >= KC_A && kc <= KC_Z) { out[0] = 'A' + (kc - KC_A); out[1] = 0; return; }
    if (kc >= KC_1 && kc <= KC_0) { out[0] = "1234567890"[kc - KC_1]; out[1] = 0; return; }
    if (kc >= KC_F1 && kc <= KC_F12) {
        uint8_t n = kc - KC_F1 + 1;
        out[0] = 'F';
        out[1] = n < 10 ? '0' + n : '1';
        out[2] = n < 10 ? 0 : '0' + (n - 10);
        out[3] = 0;
        return;
    }
    if ((kc & 0xFF00) == QK_LSFT) {
        uint16_t b = kc & 0xFF;
        if (b >= KC_1 && b <= KC_0) { out[0] = shifted_digits[b - KC_1]; out[1] = 0; return; }
        const char *sh = NULL;
        switch (b) {
            case KC_MINS: sh = "_";  break;
            case KC_EQL:  sh = "+";  break;
            case KC_LBRC: sh = "{";  break;
            case KC_RBRC: sh = "}";  break;
            case KC_BSLS: sh = "|";  break;
            case KC_SCLN: sh = ":";  break;
            case KC_QUOT: sh = "\""; break;
            case KC_GRV:  sh = "~";  break;
            case KC_COMM: sh = "<";  break;
            case KC_DOT:  sh = ">";  break;
            case KC_SLSH: sh = "?";  break;
        }
        if (sh) { strcpy(out, sh); return; }
        char tmp[4];
        kc_label(b, tmp);
        out[0] = 'S'; out[1] = tmp[0]; out[2] = tmp[0] ? tmp[1] : 0; out[3] = 0;
        return;
    }
    if (kc >= QK_TO && kc <= QK_TO_MAX)                     { layer_label("TO", kc & 0x1F, out); return; }
    if (kc >= QK_MOMENTARY && kc <= QK_MOMENTARY_MAX)       { layer_label("MO", kc & 0x1F, out); return; }
    if (kc >= QK_TOGGLE_LAYER && kc <= QK_TOGGLE_LAYER_MAX) { layer_label("TG", kc & 0x1F, out); return; }
    const char *s = "?";
    switch (kc) {
        case KC_ENT:  s = "ENT"; break;
        case KC_ESC:  s = "ESC"; break;
        case KC_BSPC: s = "BSP"; break;
        case KC_TAB:  s = "TAB"; break;
        case KC_SPC:  s = "SPC"; break;
        case KC_MINS: s = "-";   break;
        case KC_EQL:  s = "=";   break;
        case KC_LBRC: s = "[";   break;
        case KC_RBRC: s = "]";   break;
        case KC_BSLS: s = "\\";  break;
        case KC_SCLN: s = ";";   break;
        case KC_QUOT: s = "'";   break;
        case KC_GRV:  s = "`";   break;
        case KC_COMM: s = ",";   break;
        case KC_DOT:  s = ".";   break;
        case KC_SLSH: s = "/";   break;
        case KC_CAPS: s = "CAP"; break;
        case KC_PSCR: s = "PRS"; break;
        case KC_INS:  s = "INS"; break;
        case KC_HOME: s = "HOM"; break;
        case KC_PGUP: s = "PGU"; break;
        case KC_DEL:  s = "DEL"; break;
        case KC_END:  s = "END"; break;
        case KC_PGDN: s = "PGD"; break;
        case KC_RGHT: s = "\x04"; break;
        case KC_LEFT: s = "\x03"; break;
        case KC_DOWN: s = "\x02"; break;
        case KC_UP:   s = "\x01"; break;
        case KC_LCTL: case KC_RCTL: s = "CTL"; break;
        case KC_LSFT: case KC_RSFT: s = "SFT"; break;
        case KC_LALT: case KC_RALT: s = "ALT"; break;
        case KC_LGUI: case KC_RGUI: s = "GUI"; break;
        case MS_WHLU: s = "W\x01"; break;
        case MS_WHLD: s = "W\x02"; break;
    }
    strcpy(out, s);
}

// tasto effettivo: se trasparente scende ai layer inferiori
static uint16_t resolve_key(uint8_t layer, uint8_t row, uint8_t col, bool *inherited) {
    *inherited = false;
    for (int8_t l = layer; l >= 0; l--) {
        uint16_t kc = dynamic_keymap_get_keycode(l, row, col);
        if (kc != KC_TRNS) return kc;
        *inherited = true;
    }
    return KC_NO;
}
static uint16_t resolve_enc(uint8_t layer, bool clockwise) {
    for (int8_t l = layer; l >= 0; l--) {
        uint16_t kc = dynamic_keymap_get_encoder(l, 0, clockwise);
        if (kc != KC_TRNS) return kc;
    }
    return KC_NO;
}

static const int16_t COLS_X[] = {0, 25, 50, 75, 100, 127};   // linee verticali
static const int16_t ROWS_Y[] = {11, 28, 45, 63};            // linee orizzontali

static void corner_mark(int16_t x, int16_t y) {   // angolino = tasto trasparente
    px(x + 1, y + 1, true);
    px(x + 2, y + 1, true);
    px(x + 1, y + 2, true);
}

static void render_display(uint8_t layer) {
    char lbl[8];
    memset(fbuf, 0, sizeof(fbuf));

    // intestazione
    draw_text("LAYER", 2, 1, true);
    for (uint8_t i = 0; i < NUM_LAYERS; i++) {
        int16_t cx = 44 + i * 21;
        lbl[0] = '0' + i;
        lbl[1] = 0;
        if (i == layer) {
            fill_rect(cx, 0, 20, 11, true);
            draw_centered(lbl, cx, 1, 20, 9, false);
        } else {
            draw_centered(lbl, cx, 1, 20, 9, true);
        }
    }

    // tabella
    hline(0, 127, ROWS_Y[0]);
    hline(0, 127, ROWS_Y[1]);
    hline(0, COLS_X[4], ROWS_Y[2]);   // colonna manopola: cella unica per la rotazione
    hline(0, 127, ROWS_Y[3]);
    for (uint8_t i = 0; i < 6; i++) vline(COLS_X[i], ROWS_Y[0], ROWS_Y[3]);

    for (uint8_t r = 0; r < 3; r++) {
        for (uint8_t c = 0; c < 4; c++) {
            bool     inh;
            uint16_t kc = resolve_key(layer, r, c, &inh);
            int16_t  x = COLS_X[c] + 1, y = ROWS_Y[r] + 1;
            int16_t  w = COLS_X[c + 1] - COLS_X[c] - 1, h = ROWS_Y[r + 1] - ROWS_Y[r] - 1;
            if (inh) corner_mark(x, y);
            kc_label(kc, lbl);
            draw_centered(lbl, x, y, w, h, true);
        }
    }

    // manopola: pulsante
    int16_t  kx = COLS_X[4] + 1, kw = COLS_X[5] - COLS_X[4] - 1;
    bool     inh;
    uint16_t kk = resolve_key(layer, 0, 4, &inh);
    if (inh) corner_mark(kx, ROWS_Y[0] + 1);
    kc_label(kk, lbl);
    draw_centered(lbl, kx, ROWS_Y[0] + 1, kw, ROWS_Y[1] - ROWS_Y[0] - 1, true);

    // manopola: rotazione (antiorario sopra, orario sotto)
    int16_t ry = ROWS_Y[1] + 1, rh = ROWS_Y[3] - ROWS_Y[1] - 1;
    int16_t gap = 4, y0 = ry + (rh - (FONT9_HEIGHT * 2 + gap)) / 2;
    for (uint8_t i = 0; i < 2; i++) {
        char k[4];
        kc_label(resolve_enc(layer, i == 1), k);
        lbl[0] = (i == 0) ? '\x05' : '\x06';
        lbl[1] = ' ';
        strcpy(&lbl[2], k);
        draw_text(lbl, kx + (kw - text_w(lbl) + 1) / 2, y0 + i * (FONT9_HEIGHT + gap), true);
    }
}

bool oled_task_user(void) {
    uint8_t layer = get_highest_layer(layer_state | default_layer_state);
    if (layer >= NUM_LAYERS) layer = NUM_LAYERS - 1;
    render_display(layer);
    oled_write_raw((const char *)fbuf, sizeof(fbuf));   // invia solo i byte cambiati
    return false;
}
#endif
