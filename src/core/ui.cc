#include <algorithm>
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

static size_t display_width(const string& text) {
    size_t width = 0;
    for (char value : text) {
        unsigned char byte = static_cast<unsigned char>(value);
        if ((byte & 0xC0) != 0x80) {
            ++width;
        }
    }
    return width;
}

void ui_table(const vector<vector<string>>& rows) {
    size_t columns = 0;
    for (const vector<string>& row : rows) {
        columns = max(columns, row.size());
    }

    vector<size_t> widths(columns, 0);
    for (const vector<string>& row : rows) {
        for (size_t column = 0; column < row.size(); ++column) {
            widths[column] = max(widths[column], display_width(row[column]));
        }
    }

    for (const vector<string>& row : rows) {
        string line = "    - ";
        for (size_t column = 0; column < columns; ++column) {
            string cell = column < row.size() ? row[column] : "";
            line += cell;
            if (column + 1 < columns) {
                line.append(widths[column] - display_width(cell), ' ');
                line += " | ";
            }
        }
        println("{}", line);
    }
}

void ui_space() {
    println();
}

void ui_flush() {
    fflush(stdout);
}
