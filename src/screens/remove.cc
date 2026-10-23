#include "app.hh"

using namespace std;

static void render(const CampaignStore& campaigns, size_t selected) {
    ui_clear();
    ui_title("Remove campaign");

    for (size_t i = 0; i < campaigns.size(); ++i) {
        const Campaign* campaign = campaigns.at(i);
        if (campaign == nullptr) {
            continue;
        }
        string label = campaign->name() + " (" + to_string(campaign->weight()) + ")";
        ui_item(label, i == selected);
    }

    ui_space();
    ui_item("Back", selected == campaigns.size());
    ui_flush();
}

Screen remove_run(AppContext& context) {
    size_t selected = 0;
    render(context.campaigns, selected);

    for (;;) {
        Key key = input_read();
        const size_t item_count = context.campaigns.size() + 1;
        switch (key) {
            case Key::None:
                break;
            case Key::Up:
                selected = (selected + item_count - 1) % item_count;
                render(context.campaigns, selected);
                break;
            case Key::Down:
                selected = (selected + 1) % item_count;
                render(context.campaigns, selected);
                break;
            case Key::Enter:
                if (selected == context.campaigns.size()) {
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
