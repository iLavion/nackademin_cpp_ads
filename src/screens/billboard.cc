#include <print>

#include "app.hh"

using namespace std;

static void render(AppContext& context) {
    ui_clear();
    ui_title("Digital Ad Display");

    const Campaign* campaign = context.campaigns.at(context.billboard_campaign);
    if (campaign == nullptr) {
        println("  No campaign.");
        ui_flush();
        return;
    }

    const Campaign& current = *campaign;
    if (context.billboard_message >= current.message_count()) {
        context.billboard_message = 0;
    }

    print(
        "    {}\n\n    \"{}\"\n\n    Display time: {} s\n",
        current.name(),
        current.message_at(context.billboard_message),
        current.display_seconds()
    );
    ui_flush();
}

static void next_ad(AppContext& context) {
    const Campaign* campaign = context.campaigns.at(context.billboard_campaign);
    if (campaign == nullptr) {
        return;
    }

    const Campaign& current = *campaign;
    ++context.billboard_message;
    if (context.billboard_message >= current.message_count()) {
        context.billboard_message = 0;
        context.billboard_campaign = (context.billboard_campaign + 1) % context.campaigns.size();
    }
}

Screen billboard_run(AppContext& context) {
    render(context);

    for (;;) {
        Key key = input_read();
        switch (key) {
            case Key::None:
                break;
            case Key::Right:
            case Key::Enter:
            case Key::Next:
                next_ad(context);
                render(context);
                break;
            case Key::Admin:
                return Screen::Admin;
            case Key::Back:
            case Key::Quit:
                return Screen::Exit;
            default:
                break;
        }
    }
}
