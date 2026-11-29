#include <algorithm>
#include <numeric>
#include <optional>
#include <random>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "app.hh"

using namespace std;

void AdSelector::reset() {
    bag_.clear();
    position_ = 0;
    previous_customer_.clear();
    has_previous_ = false;
    fallback_ = false;
}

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

static optional<size_t>
weighted_next(const DataStore& data, mt19937& random, const string& excluded_customer) {
    int total = 0;
    for (size_t i = 0; i < data.campaign_count(); ++i) {
        const Campaign* campaign = data.campaign_at(i);
        if (campaign == nullptr || campaign->message_count() == 0) {
            continue;
        }
        if (!excluded_customer.empty() && campaign->customer_id() == excluded_customer) {
            continue;
        }
        total += campaign->weight();
    }

    if (total <= 0) {
        return nullopt;
    }

    uniform_int_distribution<int> pick(1, total);
    int value = pick(random);
    for (size_t i = 0; i < data.campaign_count(); ++i) {
        const Campaign* campaign = data.campaign_at(i);
        if (campaign == nullptr || campaign->message_count() == 0) {
            continue;
        }
        if (!excluded_customer.empty() && campaign->customer_id() == excluded_customer) {
            continue;
        }
        value -= campaign->weight();
        if (value <= 0) {
            return i;
        }
    }

    return nullopt;
}

void AdSelector::refill(const DataStore& data, mt19937& random) {
    bag_.clear();
    position_ = 0;
    fallback_ = false;

    int divisor = 0;
    for (size_t i = 0; i < data.campaign_count(); ++i) {
        const Campaign* campaign = data.campaign_at(i);
        if (campaign == nullptr || campaign->message_count() == 0) {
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
        if (campaign == nullptr || campaign->message_count() == 0) {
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

optional<size_t> AdSelector::fallback_next(const DataStore& data, mt19937& random) {
    optional<size_t> chosen = weighted_next(data, random, has_previous_ ? previous_customer_ : "");
    if (chosen) {
        const Campaign* campaign = data.campaign_at(*chosen);
        if (campaign != nullptr) {
            previous_customer_ = campaign->customer_id();
            has_previous_ = true;
        }
    }
    return chosen;
}

optional<size_t> AdSelector::next(const DataStore& data, mt19937& random) {
    unordered_set<string> customers;
    for (size_t i = 0; i < data.campaign_count(); ++i) {
        const Campaign* campaign = data.campaign_at(i);
        if (campaign != nullptr && campaign->message_count() > 0) {
            customers.insert(campaign->customer_id());
        }
    }

    if (customers.empty()) {
        return nullopt;
    }

    if (customers.size() == 1) {
        optional<size_t> chosen = weighted_next(data, random, "");
        if (chosen) {
            previous_customer_ = data.campaign_at(*chosen)->customer_id();
            has_previous_ = true;
        }
        return chosen;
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
        return nullopt;
    }

    size_t chosen = bag_[position_++];
    const Campaign* campaign = data.campaign_at(chosen);
    if (campaign != nullptr) {
        previous_customer_ = campaign->customer_id();
        has_previous_ = true;
    }
    return chosen;
}

bool select_next(AppContext& context) {
    optional<size_t> next = context.selector.next(context.data, context.random);
    if (!next) {
        context.billboard_campaign = context.data.campaign_count();
        context.billboard_message = 0;
        return false;
    }

    context.billboard_campaign = *next;

    const Campaign* campaign = context.data.campaign_at(context.billboard_campaign);
    if (campaign == nullptr || campaign->message_count() == 0) {
        context.billboard_message = 0;
        return false;
    }

    uniform_int_distribution<size_t> messages(0, campaign->message_count() - 1);
    context.billboard_message = messages(context.random);
    context.statistics.record(campaign->customer_id());
    return true;
}
