#pragma once

#define COLOR_RESET   "\033[0m"
#define COLOR_GREEN   "\033[32m"
#define COLOR_WHITE   "\033[38;2;220;225;235m"
#define COLOR_CYAN    "\033[38;2;0;242;254m"
#define COLOR_ORANGE  "\033[38;2;255;123;0m"
#define COLOR_GRAY    "\033[38;2;110;120;140m"
#define COLOR_BOLD    "\033[1m"

#define BOLD(text) COLOR_BOLD text COLOR_RESET
#define COLORIZE(color, text) color text COLOR_RESET