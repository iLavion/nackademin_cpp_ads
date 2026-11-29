#include <cstdio>
#include <cstdlib>
#include <exception>
#include <print>

#include "app.hh"

using namespace std;

int main() {
    DataStore data;
    try {
        data = DataStore::load();
    } catch (const exception& error) {
        println(stderr, "Failed to load data: {}", error.what());
        return 1;
    }

    InputState* input = input_init();
    if (input == nullptr) {
        println(stderr, "Failed to initialize terminal input.");
        return 1;
    }

    AppContext context{data};
    Screen screen = Screen::Billboard;
    while (screen != Screen::Exit) {
        switch (screen) {
            case Screen::Billboard:
                screen = billboard_run(context);
                break;
            case Screen::Admin:
                screen = admin_run();
                break;
            case Screen::Customers:
                screen = customers_run(context);
                break;
            case Screen::Campaigns:
                screen = campaigns_run(context);
                break;
            case Screen::Statistics:
                screen = statistics_run(context);
                break;
            case Screen::Options:
                screen = options_run(context);
                break;
            case Screen::Exit:
                break;
        }
    }

    ui_clear();
    input_shutdown(input);
    fflush(stdout);
    _Exit(0);
}
