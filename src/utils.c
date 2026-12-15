#include "utils.h"
#include "colors.h"

void print_logo() {
    println("");
    println(COLORIZE(COLOR_CYAN, "             _") "                 " COLORIZE(COLOR_ORANGE, " ____  ____  _____"));
    println(COLORIZE(COLOR_CYAN, "            | | __ _   ___") "     " COLORIZE(COLOR_ORANGE, "/ ___||___ \\|___ /"));
    println(COLORIZE(COLOR_CYAN, "         _ _| |/ _` | / __|") "   " COLORIZE(COLOR_ORANGE, "| |     __) | |_ \\"));
    println(COLORIZE(COLOR_CYAN, "        | |_| | (_| || (__") "   " COLORIZE(COLOR_ORANGE, " | |___ / __/ ___) |"));
    println(COLORIZE(COLOR_CYAN, "         \\___/ \\__, | \\___|") "  " COLORIZE(COLOR_ORANGE, "  \\____|_____|____/"));
    println(COLORIZE(COLOR_CYAN, "               |___/") "                   " COLORIZE(COLOR_ORANGE, ""));
    println("  " COLORIZE(COLOR_GRAY, "───────────────────────────────────────────────────────"));
    println("    " COLORIZE(COLOR_CYAN, "dgc") " " COLORIZE(COLOR_GRAY, "•") " C23 Project Scaffolder & CLI Tool");
    println("    " COLORIZE(COLOR_GRAY, "Create modern projects • Type 'dgc --help'"));
    println("");
}