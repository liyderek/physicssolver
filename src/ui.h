#ifndef UI_H
#define UI_H

#include <stdbool.h>
#include <stddef.h>

void ui_clear(void);
void ui_println(const char *text);
void ui_wait_for_key(void);
void ui_symbol_debug_viewer(void);

int ui_prompt_int_range(const char *prompt, int min_value, int max_value, bool allow_zero);
double ui_prompt_double(const char *prompt, bool *cancelled);

int ui_select_from_items(const char *title, const char *const *items, size_t count);

#endif
