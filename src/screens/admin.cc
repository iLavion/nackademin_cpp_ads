#include "app.hh"

using namespace std;

static constexpr size_t kCustomers = 0;
static constexpr size_t kCampaigns = 1;
static constexpr size_t kBack = 2;
static constexpr size_t kItemCount = 3;

static Screen activate(size_t selected) {
    switch (selected) {
        case kCustomers:
            return Screen::Customers;
        case kCampaigns:
            return Screen::Campaigns;
        default:
            return Screen::Billboard;
    }
}

static void render(size_t selected) {
    ui_clear();

    ui_title("Admin panel");

    ui_item("Customers", selected == kCustomers);
    ui_item("Campaigns", selected == kCampaigns);
    ui_item("Back", selected == kBack);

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
