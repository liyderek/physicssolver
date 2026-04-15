#include "ui.h"

#include <ctype.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <ti/getkey.h>
#include <ti/screen.h>
#include <ti/tokens.h>

#define UI_INPUT_BUFFER 32
#define UI_VISIBLE_ITEMS 5
#define UI_MENU_TEXT_WIDTH 26
#define UI_SYMBOL_BUFFER 128

#define GLYPH_DELTA   0xBE
#define GLYPH_ALPHA   0xBB
#define GLYPH_BETA    0xBC
#define GLYPH_GAMMA   0xBD
#define GLYPH_EPSILON 0xC0
#define GLYPH_LAMBDA  0xC2
#define GLYPH_MU      0xC3
#define GLYPH_PI      0xC4
#define GLYPH_RHO     0xC5
#define GLYPH_SIGMA_U 0xC6
#define GLYPH_SIGMA_L 0xC7
#define GLYPH_TAU     0xC8
#define GLYPH_PHI     0xC9
#define GLYPH_OMEGA   0xCA

typedef struct {
    const char *ascii;
    uint8_t token;
} SymbolMap;

static const SymbolMap symbol_map[] = {
    {"theta", OS_TOK_THETA},
    {"Theta", OS_TOK_THETA},
    {"THETA", OS_TOK_THETA},
    {"Delta", GLYPH_DELTA},
    {"delta", GLYPH_DELTA},
    {"lambda", GLYPH_LAMBDA},
    {"Lambda", GLYPH_LAMBDA},
    {"omega", GLYPH_OMEGA},
    {"Omega", GLYPH_OMEGA},
    {"alpha", GLYPH_ALPHA},
    {"Alpha", GLYPH_ALPHA},
    {"beta", GLYPH_BETA},
    {"Beta", GLYPH_BETA},
    {"gamma", GLYPH_GAMMA},
    {"Gamma", GLYPH_GAMMA},
    {"sigma", GLYPH_SIGMA_L},
    {"Sigma", GLYPH_SIGMA_U},
    {"tau", GLYPH_TAU},
    {"Tau", GLYPH_TAU},
    {"rho", GLYPH_RHO},
    {"Rho", GLYPH_RHO},
    {"phi", GLYPH_PHI},
    {"Phi", GLYPH_PHI},
    {"mu", GLYPH_MU},
    {"Mu", GLYPH_MU},
    {"eps", GLYPH_EPSILON},
    {"epsilon", GLYPH_EPSILON},
    {"Epsilon", GLYPH_EPSILON},
    {"pi", GLYPH_PI},
    {"Pi", GLYPH_PI},
    {"PI", GLYPH_PI}
};

static bool starts_with(const char *text, const char *prefix) {
    while (*prefix != '\0') {
        if (*text != *prefix) {
            return false;
        }
        text++;
        prefix++;
    }
    return true;
}

static bool is_ascii_letter(char c) {
    unsigned char value = (unsigned char)c;
    return isalpha(value) != 0;
}

static bool should_replace_symbol(char before, char after, char after2) {
    if (is_ascii_letter(before)) {
        return false;
    }

    if (!is_ascii_letter(after)) {
        return true;
    }

    if (isupper((unsigned char)after) != 0) {
        return true;
    }

    return !is_ascii_letter(after2);
}

static void fit_token_line(char *out_line, size_t display_width, const char *text) {
    size_t in_index = 0U;
    size_t out_index = 0U;
    size_t display_count = 0U;

    while (text[in_index] != '\0' && display_count < display_width) {
        unsigned char ch = (unsigned char)text[in_index];

        if (ch == OS_TOK_2BYTE && text[in_index + 1U] != '\0') {
            out_line[out_index++] = text[in_index++];
            out_line[out_index++] = text[in_index++];
            display_count++;
            continue;
        }

        out_line[out_index++] = text[in_index++];
        display_count++;
    }

    while (display_count < display_width) {
        out_line[out_index++] = ' ';
        display_count++;
    }

    out_line[out_index] = '\0';
}

static const char *ui_with_symbols(const char *text, char *buffer, size_t buffer_size) {
    size_t in_index = 0U;
    size_t out_index = 0U;

    while (text[in_index] != '\0' && out_index + 1U < buffer_size) {
        bool matched = false;
        size_t i;

        for (i = 0U; i < sizeof(symbol_map) / sizeof(symbol_map[0]); i++) {
            size_t ascii_len = strlen(symbol_map[i].ascii);
            char before;
            char after;
            char after2;

            before = in_index == 0U ? '\0' : text[in_index - 1U];
            after = text[in_index + ascii_len];
            after2 = text[in_index + ascii_len + 1U];

            if (!starts_with(&text[in_index], symbol_map[i].ascii)) {
                continue;
            }

            if (!should_replace_symbol(before, after, after2)) {
                continue;
            }

            if (out_index + 1U >= buffer_size) {
                buffer[out_index] = '\0';
                return buffer;
            }

            buffer[out_index++] = (char)symbol_map[i].token;
            in_index += ascii_len;
            matched = true;
            break;
        }

        if (!matched) {
            buffer[out_index++] = text[in_index++];
        }
    }

    buffer[out_index] = '\0';
    return buffer;
}

static uint16_t wait_for_menu_key(void) {
    return os_GetKey();
}

static void ui_put_line_at(uint8_t row, const char *text) {
    char line[(UI_MENU_TEXT_WIDTH * 2U) + 1U];
    char symbol_text[UI_SYMBOL_BUFFER];
    const char *rendered = ui_with_symbols(text, symbol_text, sizeof(symbol_text));

    fit_token_line(line, UI_MENU_TEXT_WIDTH, rendered);
    os_SetCursorPos(row, 0);
    os_PutStrLine(line);
}

static bool parse_int(const char *text, int *value) {
    char *endptr;
    long parsed;

    if (text == NULL || *text == '\0') {
        return false;
    }

    parsed = strtol(text, &endptr, 10);
    if (*endptr != '\0') {
        return false;
    }

    *value = (int)parsed;
    return true;
}

static bool parse_double(const char *text, double *value) {
    char *endptr;
    double parsed;

    if (text == NULL || *text == '\0') {
        return false;
    }

    parsed = strtod(text, &endptr);
    if (*endptr != '\0') {
        return false;
    }

    *value = parsed;
    return true;
}

void ui_clear(void) {
    os_ClrHome();
}

void ui_println(const char *text) {
    char symbol_text[UI_SYMBOL_BUFFER];
    os_PutStrFull(ui_with_symbols(text, symbol_text, sizeof(symbol_text)));
    os_NewLine();
}

void ui_wait_for_key(void) {
    ui_println("Press any key...");
    (void)os_GetKey();
}

static void ui_println_raw(const char *text) {
    os_PutStrFull(text);
    os_NewLine();
}

static void symbol_debug_sample_view(void) {
    static const char *const sample_names[] = {
        "Faraday delta",
        "Coulomb epsilon+pi",
        "Wave lambda",
        "Angular omega",
        "Density rho"
    };

    static const char *const sample_expr[] = {
        "|emf| = |DeltaPhi_B/Deltat|",
        "U_E = (1/(4*pi*eps0))*q1*q2/r",
        "lambda = h/p",
        "omega = omega0 + alpha*t",
        "rho = m/V"
    };

    while (true) {
        int choice = ui_select_from_items("Symbol Samples", sample_names, 5U);
        char converted[UI_SYMBOL_BUFFER];

        if (choice < 0) {
            return;
        }

        ui_clear();
        ui_println_raw("Input:");
        ui_println_raw(sample_expr[choice]);
        ui_println_raw("Output:");
        ui_println_raw(ui_with_symbols(sample_expr[choice], converted, sizeof(converted)));
        ui_wait_for_key();
    }
}

static void symbol_debug_byte_browser(void) {
    char line[32];
    int code = 0xA0;

    while (true) {
        uint16_t key;
        char glyph_line[8];

        ui_clear();
        ui_println_raw("Symbol Byte Browser");
        snprintf(line, sizeof(line), "Code: 0x%02X", code);
        ui_println_raw(line);

        glyph_line[0] = 'G';
        glyph_line[1] = ':';
        glyph_line[2] = ' ';
        glyph_line[3] = (char)code;
        glyph_line[4] = '\0';
        ui_println_raw(glyph_line);

        ui_println_raw("UP/DN +/-1  L/R +/-16");
        ui_println_raw("ENT +16   CLR back");

        key = os_GetKey();
        if (key == k_Clear) {
            return;
        }

        if (key == k_Up || key == k_AlphaUp) {
            code = (code + 1) & 0xFF;
            continue;
        }

        if (key == k_Down || key == k_AlphaDown) {
            code = (code - 1) & 0xFF;
            continue;
        }

        if (key == k_Left) {
            code = (code - 16) & 0xFF;
            continue;
        }

        if (key == k_Right || key == k_Enter || key == k_Select) {
            code = (code + 16) & 0xFF;
            continue;
        }
    }
}

static void symbol_debug_custom_test(void) {
    char input[UI_INPUT_BUFFER];
    char converted[UI_SYMBOL_BUFFER];

    while (true) {
        ui_clear();
        ui_println_raw("Custom Symbol Test");
        os_GetStringInput("Text (q=back): ", input, sizeof(input));

        if (strcmp(input, "q") == 0 || strcmp(input, "Q") == 0) {
            return;
        }

        ui_clear();
        ui_println_raw("Input:");
        ui_println_raw(input);
        ui_println_raw("Output:");
        ui_println_raw(ui_with_symbols(input, converted, sizeof(converted)));
        ui_wait_for_key();
    }
}

void ui_symbol_debug_viewer(void) {
    static const char *const debug_menu[] = {
        "Sample conversions",
        "Symbol byte browser",
        "Custom text test"
    };

    while (true) {
        int choice = ui_select_from_items("Symbol Debug", debug_menu, 3U);

        if (choice < 0) {
            return;
        }

        switch (choice) {
            case 0:
                symbol_debug_sample_view();
                break;
            case 1:
                symbol_debug_byte_browser();
                break;
            case 2:
                symbol_debug_custom_test();
                break;
            default:
                break;
        }
    }
}

int ui_prompt_int_range(const char *prompt, int min_value, int max_value, bool allow_zero) {
    char input[UI_INPUT_BUFFER];
    int value;

    while (true) {
        os_GetStringInput(prompt, input, sizeof(input));

        if (!parse_int(input, &value)) {
            ui_println("Invalid integer.");
            continue;
        }

        if (allow_zero && value == 0) {
            return 0;
        }

        if (value < min_value || value > max_value) {
            ui_println("Out of range.");
            continue;
        }

        return value;
    }
}

double ui_prompt_double(const char *prompt, bool *cancelled) {
    char input[UI_INPUT_BUFFER];
    char symbol_prompt[UI_SYMBOL_BUFFER];
    double value;

    if (cancelled != NULL) {
        *cancelled = false;
    }

    while (true) {
        os_GetStringInput(ui_with_symbols(prompt, symbol_prompt, sizeof(symbol_prompt)), input, sizeof(input));

        if (strcmp(input, "q") == 0 || strcmp(input, "Q") == 0) {
            if (cancelled != NULL) {
                *cancelled = true;
            }
            return 0.0;
        }

        if (!parse_double(input, &value)) {
            ui_println("Invalid number.");
            continue;
        }

        return value;
    }
}

int ui_select_from_items(const char *title, const char *const *items, size_t count) {
    char line[32];
    size_t selected = 0U;
    size_t top = 0U;

    os_FontSelect(os_SmallFont);

    if (count == 0) {
        os_FontSelect(os_LargeFont);
        return -1;
    }

    while (true) {
        uint16_t key;
        size_t i;
        size_t last_visible;

        if (selected < top) {
            top = selected;
        }

        if (selected >= top + UI_VISIBLE_ITEMS) {
            top = selected - UI_VISIBLE_ITEMS + 1U;
        }

        last_visible = top + UI_VISIBLE_ITEMS;
        if (last_visible > count) {
            last_visible = count;
        }

        ui_clear();
        snprintf(line, sizeof(line), "%-26.26s", title);
        ui_put_line_at(0, line);
        snprintf(line, sizeof(line), "%u/%u", (unsigned)(selected + 1U), (unsigned)count);
        ui_put_line_at(1, line);

        for (i = top; i < last_visible; i++) {
            snprintf(line, sizeof(line), "%c%3u:%-20.20s", i == selected ? '>' : ' ', (unsigned)(i + 1U), items[i]);
            ui_put_line_at((uint8_t)(2U + (i - top)), line);
        }

        for (; i < top + UI_VISIBLE_ITEMS; i++) {
            ui_put_line_at((uint8_t)(2U + (i - top)), "");
        }

        ui_put_line_at(7, "ENT select  CLR back");
        ui_put_line_at(8, "UP/DN move  L/R page");

        key = wait_for_menu_key();

        if (key == k_Clear) {
            os_FontSelect(os_LargeFont);
            return -1;
        }

        if (key == k_Enter || key == k_Select) {
            os_FontSelect(os_LargeFont);
            return (int)selected;
        }

        if (key == k_Up || key == k_AlphaUp) {
            if (selected == 0U) {
                selected = count - 1U;
            } else {
                selected--;
            }
            continue;
        }

        if (key == k_Down || key == k_AlphaDown) {
            selected++;
            if (selected >= count) {
                selected = 0U;
            }
            continue;
        }

        if (key == k_Left) {
            if (selected >= UI_VISIBLE_ITEMS) {
                selected -= UI_VISIBLE_ITEMS;
            } else {
                selected = 0U;
            }
            continue;
        }

        if (key == k_Right) {
            selected += UI_VISIBLE_ITEMS;
            if (selected >= count) {
                selected = count - 1U;
            }
            continue;
        }
    }
}
