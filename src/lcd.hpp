#pragma once
#include <stdint.h>

// 16x2 HD44780 display on A0 to A5 in 4-bit mode
void lcd_begin();
void lcd_show(const char *top, const char *bottom);

// sends one changed character at most so a pass of the main loop stays short
void lcd_tick();
