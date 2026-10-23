#include <cstdio>
#include <print>

#include "app.hh"

using namespace std;

static const char* const kReset = "\033[0m";
static const char* const kSelected = "\033[47m\033[30m";
static const char* const kIndent = "  ";

void ui_clear() {
    print("\033[2J\033[H");
}

void ui_title(const string& title) {
    print("\n{}{}\n\n", kIndent, title);
}

void ui_item(const string& label, bool selected) {
    if (selected) {
        println("{}{}> {} {}", kIndent, kSelected, label, kReset);
    } else {
        println("{}  {}", kIndent, label);
    }
}

void ui_space() {
    println();
}

void ui_flush() {
    fflush(stdout);
}
