#include <cstddef>
#include <random>
#include <string>
#include <unordered_map>

#include "test_helpers.hh"

using namespace std;

void test_selection() {
    DataStore data = make_seed_data();
    AdSelector selector;
    mt19937 random(12345);

    unordered_map<string, size_t> counts;
    string previous;
    size_t repeats = 0;
    const size_t cycles = 10000;

    for (size_t i = 0; i < 29 * cycles; ++i) {
        optional<size_t> next = selector.next(data, random);
        if (!next) {
            check(false, "seed data always has a selection");
            return;
        }
        const Campaign* campaign = data.campaign_at(*next);
        ++counts[campaign->customer_id()];
        if (campaign->customer_id() == previous) {
            ++repeats;
        }
        previous = campaign->customer_id();
    }

    check(repeats == 0, "seed data has no adjacent repeats");
    check(
        count_of(counts, "harry") == 10 * cycles && count_of(counts, "anka") == 6 * cycles
            && count_of(counts, "petter") == 3 * cycles && count_of(counts, "langben") == 8 * cycles
            && count_of(counts, "egen") == 2 * cycles,
        "seed data matches the 29-view quotas"
    );

    DataStore draft;
    add_customer(draft, "draft");
    add_customer(draft, "active");
    draft.add_campaign(make_campaign("draft", 999999, 0));
    draft.add_campaign(make_campaign("active", 1000, 1));

    AdSelector draft_selector;
    mt19937 draft_random(7);
    bool draft_selected = false;
    for (int i = 0; i < 1000; ++i) {
        optional<size_t> next = draft_selector.next(draft, draft_random);
        if (!next) {
            check(false, "store with one active campaign always has a selection");
            return;
        }
        if (draft.campaign_at(*next)->customer_id() == "draft") {
            draft_selected = true;
        }
    }
    check(!draft_selected, "zero-message campaign is never selected");

    DataStore empty;
    add_customer(empty, "draft");
    empty.add_campaign(make_campaign("draft", 5000, 0));
    AdSelector empty_selector;
    mt19937 empty_random(9);
    check(
        !empty_selector.next(empty, empty_random).has_value(),
        "store with only empty campaigns has no selection"
    );

    DataStore solo;
    add_customer(solo, "solo");
    solo.add_campaign(make_campaign("solo", 1000, 1));
    solo.add_campaign(make_campaign("solo", 3000, 1));
    AdSelector solo_selector;
    mt19937 solo_random(11);
    size_t solo_empty = 0;
    for (int i = 0; i < 1000; ++i) {
        if (!solo_selector.next(solo, solo_random)) {
            ++solo_empty;
        }
    }
    check(solo_empty == 0, "single customer with multiple campaigns always has a selection");

    DataStore two;
    add_customer(two, "a");
    add_customer(two, "b");
    two.add_campaign(make_campaign("a", 3000, 1));
    two.add_campaign(make_campaign("b", 1000, 1));
    AdSelector two_selector;
    mt19937 two_random(13);
    string two_previous;
    size_t two_repeats = 0;
    size_t a = 0;
    size_t b = 0;
    for (int i = 0; i < 10000; ++i) {
        optional<size_t> next = two_selector.next(two, two_random);
        if (!next) {
            check(false, "two customers always have a selection");
            return;
        }
        const Campaign* campaign = two.campaign_at(*next);
        if (campaign->customer_id() == two_previous) {
            ++two_repeats;
        }
        if (campaign->customer_id() == "a") {
            ++a;
        } else {
            ++b;
        }
        two_previous = campaign->customer_id();
    }
    check(two_repeats == 0 && a > 0 && b > 0, "two customers have no repeats and both appear");

    DataStore dominant;
    add_customer(dominant, "a");
    add_customer(dominant, "b");
    add_customer(dominant, "c");
    dominant.add_campaign(make_campaign("a", 5000, 1));
    dominant.add_campaign(make_campaign("b", 1000, 1));
    dominant.add_campaign(make_campaign("c", 1000, 1));
    AdSelector dominant_selector;
    mt19937 dominant_random(17);
    string dominant_previous;
    size_t dominant_repeats = 0;
    for (int i = 0; i < 10000; ++i) {
        optional<size_t> next = dominant_selector.next(dominant, dominant_random);
        if (!next) {
            check(false, "dominant weight store always has a selection");
            return;
        }
        const Campaign* campaign = dominant.campaign_at(*next);
        if (campaign->customer_id() == dominant_previous) {
            ++dominant_repeats;
        }
        dominant_previous = campaign->customer_id();
    }
    check(dominant_repeats == 0, "dominant weight run has no adjacent repeats");
}
