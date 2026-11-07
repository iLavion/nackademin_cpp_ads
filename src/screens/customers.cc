#include <print>

#include "app.hh"

using namespace std;

static void render(AppContext& context) {
    ui_clear();
    ui_title("Customers");

    if (context.data.customer_count() == 0) {
        println("    No customers.");
    }

    vector<vector<string>> rows;
    for (size_t i = 0; i < context.data.customer_count(); ++i) {
        const Customer* customer = context.data.customer_at(i);
        if (customer == nullptr) {
            continue;
        }
        rows.push_back({
            customer->id(),
            customer->name(),
            to_string(context.data.customer_message_count(i)) + " msg",
            customer->created_at(),
        });
    }
    ui_table(rows);

    ui_space();
    ui_item("Go back", true);
    ui_flush();
}

Screen customers_run(AppContext& context) {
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
