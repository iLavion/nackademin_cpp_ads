#include <cstddef>
#include <format>
#include <optional>
#include <print>
#include <string>
#include <vector>

#include "app.hh"

using namespace std;

static constexpr size_t kSimulate = 0;
static constexpr size_t kBack = 1;
static constexpr size_t kActionCount = 2;
static constexpr int kMaxViews = 1000000;

static void render(AppContext& context, size_t selected) {
    ui_clear();
    ui_title("Statistics");

    vector<vector<string>> rows;
    for (size_t i = 0; i < context.data.customer_count(); ++i) {
        const Customer* customer = context.data.customer_at(i);
        if (customer == nullptr) {
            continue;
        }

        size_t count = context.statistics.count(customer->id());
        double share = context.statistics.total() == 0
            ? 0.0
            : 100.0 * static_cast<double>(count) / static_cast<double>(context.statistics.total());
        rows.push_back({
            customer->name(),
            to_string(count),
            format("{:.1f}%", share),
        });
    }

    if (rows.empty()) {
        println("    No customers.");
    } else {
        ui_table(rows);
    }

    ui_space();
    println("    Total views: {}", context.statistics.total());

    ui_space();
    ui_item("Simulate views", selected == kSimulate);
    ui_space();
    ui_item("Go back", selected == kBack);
    ui_flush();
}

static void simulate(AppContext& context) {
    optional<int> views = ui_number("Simulate views", "Number of views:", "");
    if (!views) {
        return;
    }
    if (*views > kMaxViews) {
        ui_error("Enter at most " + to_string(kMaxViews) + " views.");
        return;
    }

    int simulated = 0;
    for (int i = 0; i < *views; ++i) {
        if (!select_next(context)) {
            break;
        }
        ++simulated;
    }

    if (simulated == 0) {
        ui_error("No campaigns with messages are available.");
    } else if (simulated < *views) {
        ui_error("Simulated " + to_string(simulated) + " of " + to_string(*views) + " views.");
    }
}

Screen statistics_run(AppContext& context) {
    size_t selected = 0;
    render(context, selected);

    for (;;) {
        Key key = input_read();
        if (key == Key::Up) {
            selected = (selected + kActionCount - 1) % kActionCount;
            render(context, selected);
        } else if (key == Key::Down) {
            selected = (selected + 1) % kActionCount;
            render(context, selected);
        } else if (key == Key::Back) {
            return Screen::Admin;
        } else if (key == Key::Quit) {
            return Screen::Exit;
        } else if (key == Key::Enter) {
            if (selected == kBack) {
                return Screen::Admin;
            }
            simulate(context);
            render(context, selected);
        }
    }
}
