#include <numeric>
#include <print>

#include "app.hh"

using namespace std;

static int weight_divisor(const DataStore& data) {
    int divisor = 0;
    for (size_t i = 0; i < data.campaign_count(); ++i) {
        const Campaign* campaign = data.campaign_at(i);
        if (campaign == nullptr) {
            continue;
        }
        divisor = divisor == 0 ? campaign->weight() : gcd(divisor, campaign->weight());
    }
    return divisor;
}

static void render(AppContext& context) {
    ui_clear();
    ui_title("Campaigns");

    if (context.data.campaign_count() == 0) {
        println("    No campaigns.");
    }

    int divisor = weight_divisor(context.data);
    vector<vector<string>> rows;
    for (size_t i = 0; i < context.data.campaign_count(); ++i) {
        const Campaign* campaign = context.data.campaign_at(i);
        if (campaign == nullptr) {
            continue;
        }

        int quota = divisor > 0 ? campaign->weight() / divisor : 0;
        rows.push_back({
            context.data.customer_name(campaign->customer_id()),
            to_string(quota) + "q",
            to_string(campaign->display_seconds()) + "s",
            to_string(campaign->message_count()) + " msg",
        });
    }
    ui_table(rows);

    ui_space();
    ui_item("Go back", true);
    ui_flush();
}

Screen campaigns_run(AppContext& context) {
    render(context);

    for (;;) {
        Key key = input_read();
        switch (key) {
            case Key::None:
                break;
            case Key::Enter:
            case Key::Back:
                return Screen::Admin;
            case Key::Quit:
                return Screen::Exit;
            default:
                break;
        }
    }
}
