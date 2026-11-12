#include <optional>
#include <print>
#include <stdexcept>
#include <string>
#include <vector>

#include "app.hh"

using namespace std;

static constexpr size_t kCreate = 0;
static constexpr size_t kEdit = 1;
static constexpr size_t kRemove = 2;
static constexpr size_t kBack = 3;
static constexpr size_t kActionCount = 4;

static vector<vector<string>> customer_rows(const DataStore& data) {
    vector<vector<string>> rows;
    for (size_t i = 0; i < data.customer_count(); ++i) {
        const Customer* customer = data.customer_at(i);
        if (customer == nullptr) {
            continue;
        }
        rows.push_back({
            customer->id(),
            customer->name(),
            to_string(data.customer_message_count(i)) + " msg",
            customer->created_at(),
        });
    }
    return rows;
}

static void render(AppContext& context, size_t selected) {
    ui_clear();
    ui_title("Customers");

    if (context.data.customer_count() == 0) {
        println("    No customers.");
    } else {
        ui_table(customer_rows(context.data));
    }

    ui_space();
    ui_item("Create new customer", selected == kCreate);
    ui_item("Edit customer", selected == kEdit);
    ui_item("Remove customer", selected == kRemove);
    ui_space();
    ui_item("Go back", selected == kBack);
    ui_flush();
}

static optional<size_t> select_customer(AppContext& context, const string& title) {
    vector<string> labels;
    for (size_t i = 0; i < context.data.customer_count(); ++i) {
        const Customer* customer = context.data.customer_at(i);
        if (customer != nullptr) {
            labels.push_back(customer->name());
        }
    }
    return ui_select(title, labels);
}

static void create_customer(AppContext& context) {
    optional<string> name = ui_text_editor("Create customer", "Enter name:");
    if (!name) {
        return;
    }

    try {
        context.data.create_customer(*name, context.random);
        context.data.save();
    } catch (const exception& error) {
        ui_error(error.what());
    }
}

static void edit_customer(AppContext& context) {
    if (context.data.customer_count() == 0) {
        ui_error("No customers to edit.");
        return;
    }

    optional<size_t> index = select_customer(context, "Edit customer");
    if (!index) {
        return;
    }

    const Customer* customer = context.data.customer_at(*index);
    if (customer == nullptr) {
        return;
    }

    optional<string> name = ui_text_editor("Edit customer", "Enter name:", customer->name());
    if (!name) {
        return;
    }

    try {
        context.data.update_customer(*index, *name);
        context.data.save();
    } catch (const exception& error) {
        ui_error(error.what());
    }
}

static void remove_customer(AppContext& context) {
    if (context.data.customer_count() == 0) {
        ui_error("No customers to remove.");
        return;
    }

    optional<size_t> index = select_customer(context, "Remove customer");
    if (!index) {
        return;
    }

    const Customer* customer = context.data.customer_at(*index);
    if (customer == nullptr) {
        return;
    }

    string question = "Remove \"" + customer->name() + "\"";
    if (context.data.customer_has_campaigns(customer->id())) {
        question += " and all their campaigns?";
    } else {
        question += "?";
    }

    if (!ui_confirm("Remove customer", question)) {
        return;
    }

    try {
        context.data.remove_customer(*index);
        context.selector.reset();
        context.data.save();
    } catch (const exception& error) {
        ui_error(error.what());
    }
}

Screen customers_run(AppContext& context) {
    size_t selected = 0;
    render(context, selected);

    for (;;) {
        Key key = input_read();
        switch (key) {
            case Key::None:
                break;
            case Key::Up:
                selected = (selected + kActionCount - 1) % kActionCount;
                render(context, selected);
                break;
            case Key::Down:
                selected = (selected + 1) % kActionCount;
                render(context, selected);
                break;
            case Key::Enter:
                switch (selected) {
                    case kCreate:
                        create_customer(context);
                        break;
                    case kEdit:
                        edit_customer(context);
                        break;
                    case kRemove:
                        remove_customer(context);
                        break;
                    default:
                        return Screen::Admin;
                }
                render(context, selected);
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
