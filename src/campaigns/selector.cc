#include <algorithm>
#include <numeric>
#include <random>
#include <string>
#include <unordered_map>
#include <vector>

#include "app.hh"

using namespace std;

static int
max_customer_remaining(const vector<int>& remaining, const vector<string>& customer_ids) {
    unordered_map<string, int> totals;
    for (size_t i = 0; i < remaining.size(); ++i) {
        if (remaining[i] > 0) {
            totals[customer_ids[i]] += remaining[i];
        }
    }

    int largest = 0;
    for (const auto& entry : totals) {
        largest = max(largest, entry.second);
    }
    return largest;
}

void AdSelector::refill(const DataStore& data, mt19937& random) {
    bag_.clear();
    position_ = 0;
    fallback_ = false;

    int divisor = 0;
    for (size_t i = 0; i < data.campaign_count(); ++i) {
        const Campaign* campaign = data.campaign_at(i);
        if (campaign == nullptr) {
            continue;
        }
        divisor = divisor == 0 ? campaign->weight() : gcd(divisor, campaign->weight());
    }
    if (divisor <= 0) {
        return;
    }

    vector<int> remaining(data.campaign_count(), 0);
    vector<string> customer_ids(data.campaign_count());
    size_t total = 0;
    for (size_t i = 0; i < data.campaign_count(); ++i) {
        const Campaign* campaign = data.campaign_at(i);
        if (campaign == nullptr) {
            continue;
        }
        remaining[i] = campaign->weight() / divisor;
        customer_ids[i] = campaign->customer_id();
        total += static_cast<size_t>(remaining[i]);
    }

    int largest = max_customer_remaining(remaining, customer_ids);
    if (largest > static_cast<int>(total) - largest + 1) {
        fallback_ = true;
        return;
    }

    string previous_customer = previous_customer_;
    bool has_previous = has_previous_;

    while (total > 0) {
        vector<size_t> candidates;
        for (size_t i = 0; i < remaining.size(); ++i) {
            if (remaining[i] == 0) {
                continue;
            }
            if (has_previous && customer_ids[i] == previous_customer) {
                continue;
            }

            remaining[i]--;
            size_t next_total = total - 1;
            int remaining_largest = max_customer_remaining(remaining, customer_ids);
            if (remaining_largest <= static_cast<int>(next_total) - remaining_largest + 1) {
                candidates.push_back(i);
            }
            remaining[i]++;
        }

        if (candidates.empty()) {
            fallback_ = true;
            bag_.clear();
            return;
        }

        uniform_int_distribution<size_t> pick(0, candidates.size() - 1);
        size_t chosen = candidates[pick(random)];
        bag_.push_back(chosen);
        remaining[chosen]--;
        total--;
        previous_customer = customer_ids[chosen];
        has_previous = true;
    }
}

size_t AdSelector::fallback_next(const DataStore& data, mt19937& random) {
    int total = 0;
    for (size_t i = 0; i < data.campaign_count(); ++i) {
        const Campaign* campaign = data.campaign_at(i);
        if (campaign == nullptr) {
            continue;
        }
        if (has_previous_ && campaign->customer_id() == previous_customer_) {
            continue;
        }
        total += campaign->weight();
    }

    if (total <= 0) {
        return 0;
    }

    uniform_int_distribution<int> pick(1, total);
    int value = pick(random);
    for (size_t i = 0; i < data.campaign_count(); ++i) {
        const Campaign* campaign = data.campaign_at(i);
        if (campaign == nullptr
            || (has_previous_ && campaign->customer_id() == previous_customer_)) {
            continue;
        }
        value -= campaign->weight();
        if (value <= 0) {
            previous_customer_ = campaign->customer_id();
            has_previous_ = true;
            return i;
        }
    }

    return 0;
}

size_t AdSelector::next(const DataStore& data, mt19937& random) {
    if (data.campaign_count() <= 1) {
        const Campaign* campaign = data.campaign_at(0);
        if (campaign != nullptr) {
            previous_customer_ = campaign->customer_id();
            has_previous_ = true;
        }
        return 0;
    }

    if (fallback_) {
        return fallback_next(data, random);
    }

    if (position_ >= bag_.size()) {
        refill(data, random);
        if (fallback_) {
            return fallback_next(data, random);
        }
    }
    if (bag_.empty()) {
        return 0;
    }

    size_t chosen = bag_[position_++];
    const Campaign* campaign = data.campaign_at(chosen);
    if (campaign != nullptr) {
        previous_customer_ = campaign->customer_id();
        has_previous_ = true;
    }
    return chosen;
}
