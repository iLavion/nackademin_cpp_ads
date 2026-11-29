#include <exception>
#include <print>

#include "app.hh"

using namespace std;

static constexpr size_t kReset = 0;
static constexpr size_t kBack = 1;
static constexpr size_t kItemCount = 2;

static void reset_data(AppContext& context) {
    if (!ui_confirm("Reset data", "Replace all data with the seed and reset statistics?")) {
        return;
    }

    try {
        context.data.reset();
        context.selector.reset();
        context.statistics.reset();
        context.billboard_campaign = 0;
        context.billboard_message = 0;
    } catch (const exception& error) {
        ui_error(error.what());
    }
}

static void render(size_t selected) {
    ui_clear();
    ui_title("Options");

    ui_item("Reset data to default", selected == kReset);

    ui_space();
    ui_item("Go back", selected == kBack);
    ui_flush();
}

Screen options_run(AppContext& context) {
    size_t selected = 0;
    render(selected);

    for (;;) {
        Key key = input_read();
        if (key == Key::Up || key == Key::Down) {
            selected = (selected + 1) % kItemCount;
            render(selected);
        } else if (key == Key::Back) {
            return Screen::Admin;
        } else if (key == Key::Quit) {
            return Screen::Exit;
        } else if (key == Key::Enter) {
            if (selected == kBack) {
                return Screen::Admin;
            }
            reset_data(context);
            render(selected);
        }
    }
}
