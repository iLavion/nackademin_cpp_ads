#include "app.hh"

using namespace std;

static constexpr size_t kFieldCount = 4;
static constexpr size_t kSaveIndex = 4;
static constexpr size_t kBackIndex = 5;
static constexpr size_t kItemCount = 6;

static const char* const kFields[kFieldCount] = {
    "Name",
    "Weight",
    "Display time",
    "Messages",
};

static void render(size_t selected) {
    ui_clear();
    ui_title("Create campaign");

    for (size_t i = 0; i < kFieldCount; ++i) {
        ui_item(kFields[i], i == selected);
    }

    ui_space();
    ui_item("Save", selected == kSaveIndex);
    ui_item("Back", selected == kBackIndex);
    ui_flush();
}

Screen create_run() {
    size_t selected = 0;
    render(selected);

    for (;;) {
        Key key = input_read();
        switch (key) {
            case Key::None:
                break;
            case Key::Up:
                selected = (selected + kItemCount - 1) % kItemCount;
                render(selected);
                break;
            case Key::Down:
                selected = (selected + 1) % kItemCount;
                render(selected);
                break;
            case Key::Enter:
                if (selected >= kSaveIndex) {
                    return Screen::Admin;
                }
                break;
            case Key::Back:
                return Screen::Admin;
            case Key::Quit:
                return Screen::Exit;
            default:
                break;
        }
    }
}
