#include <algorithm>
#include <chrono>
#include <print>
#include <random>
#include <string>

#include "app.hh"

using namespace std;

static const string kDivider(24, '=');

static const char* const kReset = "\033[0m";
static const char* const kTitleColor = "\033[36m";
static const char* const kDividerColor = "\033[36m";
static const char* const kNameColor = "\033[37m";
static const char* const kMessageColor = "\033[33m";
static const char* const kTimeColor = "\033[32m";
static const char* const kErrorColor = "\033[31m";

static void render_time(double seconds_left) {
    print("\r{}[{:.1f}s]{}\033[K", kTimeColor, max(0.0, seconds_left), kReset);
    ui_flush();
}

static void render(AppContext& context, double seconds_left) {
    ui_clear();

    const Campaign* campaign = context.data.campaign_at(context.billboard_campaign);

    println("{}{}{}", kTitleColor, "Digital Ad Display", kReset);
    println("{}{}{}", kDividerColor, kDivider, kReset);

    if (campaign == nullptr) {
        println("{}No campaigns are available at the moment.{}", kErrorColor, kReset);
        ui_flush();
        return;
    }

    const Campaign& current = *campaign;
    if (context.billboard_message >= current.message_count()) {
        context.billboard_message = 0;
    }

    println("{}{}{}", kNameColor, context.data.customer_name(current.customer_id()), kReset);
    println("{}{}{}", kMessageColor, current.message_at(context.billboard_message), kReset);
    println("{}{}{}", kDividerColor, kDivider, kReset);
    render_time(seconds_left);
}

static void next_ad(AppContext& context) {
    if (context.data.campaign_count() == 0) {
        return;
    }

    context.billboard_campaign = context.selector.next(context.data, context.random);

    const Campaign* campaign = context.data.campaign_at(context.billboard_campaign);
    if (campaign == nullptr || campaign->message_count() == 0) {
        context.billboard_message = 0;
        return;
    }

    uniform_int_distribution<size_t> messages(0, campaign->message_count() - 1);
    context.billboard_message = messages(context.random);
}

Screen billboard_run(AppContext& context) {
    auto deadline = chrono::steady_clock::now();
    double duration = 0.0;

    auto restart = [&]() {
        const Campaign* campaign = context.data.campaign_at(context.billboard_campaign);
        duration = campaign == nullptr ? 0.0 : static_cast<double>(campaign->display_seconds());
        deadline = chrono::steady_clock::now()
            + chrono::duration_cast<chrono::steady_clock::duration>(
                       chrono::duration<double>(duration)
            );
    };

    next_ad(context);
    restart();
    render(context, duration);

    for (;;) {
        bool redraw = false;

        Key key = input_read_for(100);
        switch (key) {
            case Key::None:
                break;
            case Key::Right:
            case Key::Enter:
            case Key::Next:
                next_ad(context);
                restart();
                redraw = true;
                break;
            case Key::Admin:
                return Screen::Admin;
            case Key::Back:
            case Key::Quit:
                return Screen::Exit;
            default:
                break;
        }

        auto now = chrono::steady_clock::now();
        if (now >= deadline) {
            next_ad(context);
            restart();
            redraw = true;
            now = chrono::steady_clock::now();
        }

        double remaining = max(0.0, chrono::duration<double>(deadline - now).count());
        if (redraw) {
            render(context, remaining);
        } else {
            render_time(remaining);
        }
    }
}
