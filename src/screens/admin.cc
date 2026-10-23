#include "app.hh"

using namespace std;

static constexpr size_t kActionCount = 3;
static constexpr size_t kBackIndex = 3;
static constexpr size_t kItemCount = 4;

static Screen activate(size_t selected) {
    switch (selected) {
        case 0:
            return Screen::Create;
        case 1:
            return Screen::Edit;
        case 2:
            return Screen::Remove;
        default:
            return Screen::Billboard;
    }
}

static void render(size_t selected) {
    ui_clear();
    ui_title("Admin panel");

    static const char* const actions[kActionCount] = {
        "Create",
        "Edit",
        "Remove",
    };
    for (size_t i = 0; i < kActionCount; ++i) {
        ui_item(actions[i], i == selected);
    }

    ui_space();
    ui_item("Back", selected == kBackIndex);
    ui_flush();
}

Screen admin_run() {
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
                return activate(selected);
            case Key::Back:
                return Screen::Billboard;
            case Key::Quit:
                return Screen::Exit;
            default:
                break;
        }
    }
}
