#include <algorithm>
#include <charconv>
#include <cstdio>
#include <print>
#include <system_error>

#include "app.hh"

using namespace std;

#define RESET "\033[0m"
#define BG "\033[47m"
#define BLACK "\033[30m"
#define GREEN "\033[32m"
#define RED "\033[31m"
#define YELLOW "\033[33m"

static const char* const kIndent = "  ";

void ui_clear() {
    print("\033[2J\033[H");
}

void ui_title(const string& title) {
    print("\n{}{}{}{}\n\n", kIndent, YELLOW, title, RESET);
}

void ui_item(const string& label, bool selected) {
    if (selected) {
        println("{}{}{}> {} {}", kIndent, BG, BLACK, label, RESET);
    } else {
        println("{}  {}", kIndent, label);
    }
}

optional<size_t> ui_select(const string& title, const vector<string>& labels) {
    if (labels.empty()) {
        return nullopt;
    }

    size_t count = labels.size();
    size_t selected = 0;
    for (;;) {
        ui_clear();
        ui_title(title);

        for (size_t i = 0; i < count; ++i) {
            ui_item(labels[i], i == selected);
        }

        ui_space();
        ui_item("Back", selected == count);
        ui_flush();

        Key key = input_read();
        switch (key) {
            case Key::Up:
                selected = (selected + count) % (count + 1);
                break;
            case Key::Down:
                selected = (selected + 1) % (count + 1);
                break;
            case Key::Enter:
                if (selected == count) {
                    return nullopt;
                }
                return selected;
            case Key::Back:
            case Key::Quit:
                return nullopt;
            default:
                break;
        }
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

vector<string> ui_columns(const vector<vector<string>>& rows) {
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

    vector<string> lines;
    for (const vector<string>& row : rows) {
        string line;
        for (size_t column = 0; column < columns; ++column) {
            string cell = column < row.size() ? row[column] : "";
            line += cell;
            if (column + 1 < columns) {
                line.append(widths[column] - display_width(cell), ' ');
                line += " | ";
            }
        }
        lines.push_back(line);
    }
    return lines;
}

void ui_table(const vector<vector<string>>& rows) {
    for (const string& line : ui_columns(rows)) {
        println("    - {}", line);
    }
}

static void erase_last_utf8(string& value) {
    while (!value.empty() && (static_cast<unsigned char>(value.back()) & 0xC0) == 0x80) {
        value.pop_back();
    }
    if (!value.empty()) {
        value.pop_back();
    }
}

static void render_text_input(const string& title, const string& label, const string& value) {
    ui_clear();
    ui_title(title);
    println("{}{}{}", kIndent, YELLOW, label);
    print("{}{}> {}{}", kIndent, GREEN, value, RESET);
    ui_flush();
}

static void update_text_input(const string& value) {
    print("\r{}{}> {}{}\033[K", kIndent, GREEN, value, RESET);
    ui_flush();
}

optional<string> ui_text_editor(const string& title, const string& label, const string& initial) {
    string value = initial;

    for (;;) {
        render_text_input(title, label, value);

        for (;;) {
            InputEvent event = input_event();
            if (!event.text.empty()) {
                value += event.text;
                update_text_input(value);
                continue;
            }

            switch (event.key) {
                case Key::Backspace:
                    erase_last_utf8(value);
                    update_text_input(value);
                    break;
                case Key::Enter:
                    break;
                case Key::Back:
                case Key::Quit:
                    return nullopt;
                default:
                    continue;
            }

            if (event.key == Key::Enter) {
                break;
            }
        }

        size_t selected = 0;
        for (;;) {
            ui_clear();
            ui_title(title);
            println("{}{}{}", kIndent, YELLOW, label);
            println("{}{}> {}{}", kIndent, GREEN, value, RESET);
            ui_space();
            ui_item("Save", selected == 0);
            ui_item("Edit", selected == 1);
            ui_item("Cancel", selected == 2);
            ui_flush();

            Key key = input_read();
            switch (key) {
                case Key::Up:
                    selected = (selected + 2) % 3;
                    break;
                case Key::Down:
                    selected = (selected + 1) % 3;
                    break;
                case Key::Enter:
                    if (selected == 0) {
                        return value;
                    }
                    if (selected == 1) {
                        break;
                    }
                    return nullopt;
                case Key::Back:
                case Key::Quit:
                    return nullopt;
                default:
                    break;
            }

            if (key == Key::Enter && selected == 1) {
                break;
            }
        }
    }
}

static optional<int> parse_number(const string& text) {
    int value = 0;
    const char* begin = text.data();
    const char* end = begin + text.size();
    from_chars_result result = from_chars(begin, end, value);
    if (result.ec != errc{} || result.ptr != end || value <= 0) {
        return nullopt;
    }
    return value;
}

optional<int> ui_number(const string& title, const string& label, const string& initial) {
    string text = initial;
    for (;;) {
        optional<string> input = ui_text_editor(title, label, text);
        if (!input) {
            return nullopt;
        }

        optional<int> value = parse_number(*input);
        if (value) {
            return value;
        }

        text = *input;
        ui_error("Enter a whole number greater than zero.");
    }
}

bool ui_confirm(const string& title, const string& question) {
    size_t selected = 0;

    for (;;) {
        ui_clear();
        ui_title(title);
        println("{}{}", kIndent, question);
        ui_space();
        ui_item("Cancel", selected == 0);
        ui_item("Confirm", selected == 1);
        ui_flush();

        Key key = input_read();
        switch (key) {
            case Key::Up:
            case Key::Down:
                selected = (selected + 1) % 2;
                break;
            case Key::Enter:
                return selected == 1;
            case Key::Back:
            case Key::Quit:
                return false;
            default:
                break;
        }
    }
}

void ui_error(const string& message) {
    ui_clear();
    println("{}{}{}", RED, message, RESET);
    ui_space();
    println("  Press any key.");
    ui_flush();
    input_read();
}

void ui_space() {
    println();
}

void ui_flush() {
    fflush(stdout);
}
