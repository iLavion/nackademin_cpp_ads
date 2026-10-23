#include <print>

#include "app.hh"

using namespace std;

int main() {
    InputState* input = input_init();
    if (input == nullptr) {
        println(stderr, "Failed to initialize terminal input.");
        return 1;
    }

    CampaignStore campaigns = CampaignStore::load();
    AppContext context{campaigns};
    Screen screen = Screen::Billboard;
    while (screen != Screen::Exit) {
        switch (screen) {
            case Screen::Billboard:
                screen = billboard_run(context);
                break;
            case Screen::Admin:
                screen = admin_run();
                break;
            case Screen::Create:
                screen = create_run();
                break;
            case Screen::Edit:
                screen = edit_run(context);
                break;
            case Screen::Remove:
                screen = remove_run(context);
                break;
            case Screen::Exit:
                break;
        }
    }

    ui_clear();
    input_shutdown(input);
    return 0;
}
