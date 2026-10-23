#include <stdexcept>
#include <utility>

#include "app.hh"

using namespace std;

// clang-format off
Campaign::Campaign(
    string name,
    int weight,
    int display_seconds,
    vector<string> messages
) : name_(std::move(name)), weight_(weight), display_seconds_(display_seconds),
    messages_(std::move(messages))
{
    if (name_.empty()) {
        throw invalid_argument("campaign name must not be empty");
    }
    if (weight_ <= 0) {
        throw invalid_argument("campaign weight must be greater than zero");
    }
    if (display_seconds_ <= 0) {
        throw invalid_argument("display time must be greater than zero");
    }
    if (messages_.empty()) {
        throw invalid_argument("campaign must have at least one message");
    }
    for (const string& message : messages_) {
        if (message.empty()) {
            throw invalid_argument("campaign messages must not be empty");
        }
    }
}

CampaignStore CampaignStore::load() {
    CampaignStore store;

    store.add(Campaign(
        "Hederlige Harrys Bilar",
        5000,
        20,
        {
            "Köp bil hos Harry",
            "En god bilaffär (för Harry)",
            "Hederlige Harrys Bilar",
        }
    ));
    store.add(Campaign(
        "Farmor Ankas Pajer",
        3000,
        20,
        {
            "Köp paj hos Farmor Anka",
            "Skynda innan Mårten ätit alla pajer",
        }
    ));
    store.add(Campaign(
        "Svarte Petters Svartbyggen",
        1500,
        20,
        {
            "Låt Petter bygga åt dig",
            "Bygga svart? Ring Petter",
        }
    ));
    store.add(Campaign(
        "Långbens detektivbyrå",
        4000,
        20,
        {
            "Mysterier? Ring Långben",
            "Långben fixar biffen",
        }
    ));
    store.add(Campaign("Reklambyråns egen annons", 1000, 20, {"Synas här? IOTs Reklambyrå"}));

    return store;
}
