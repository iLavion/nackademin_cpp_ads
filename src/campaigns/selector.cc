#include <algorithm>
#include <numeric>
#include <random>
#include <vector>

#include "app.hh"

using namespace std;

void AdSelector::refill(const CampaignStore& campaigns, mt19937& random) {
    bag_.clear();
    position_ = 0;
    fallback_ = false;

    int divisor = 0;
    for (size_t i = 0; i < campaigns.size(); ++i) {
        const Campaign* campaign = campaigns.at(i);
        if (campaign == nullptr) {
            continue;
        }
        divisor = divisor == 0 ? campaign->weight() : gcd(divisor, campaign->weight());
    }

    if (divisor <= 0) {
        return;
    }

    vector<int> remaining(campaigns.size(), 0);
    size_t total = 0;
    for (size_t i = 0; i < campaigns.size(); ++i) {
        const Campaign* campaign = campaigns.at(i);
        if (campaign == nullptr) {
            continue;
        }
        remaining[i] = campaign->weight() / divisor;
        total += static_cast<size_t>(remaining[i]);
    }

    int largest = 0;
    for (int count : remaining) {
        largest = max(largest, count);
    }

    if (largest > static_cast<int>(total) - largest + 1) {
        fallback_ = true;
        return;
    }

    size_t previous = previous_;
    bool has_previous = has_previous_;

    while (total > 0) {
        vector<size_t> candidates;
        for (size_t i = 0; i < remaining.size(); ++i) {
            if (remaining[i] == 0) {
                continue;
            }

            if (has_previous && i == previous) {
                continue;
            }

            remaining[i]--;
            size_t next_total = total - 1;
            int remaining_largest = 0;

            for (int count : remaining) {
                remaining_largest = max(remaining_largest, count);
            }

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
        previous = chosen;
        has_previous = true;
    }
}

size_t AdSelector::fallback_next(const CampaignStore& campaigns, mt19937& random) {
    int total = 0;
    for (size_t i = 0; i < campaigns.size(); ++i) {
        const Campaign* campaign = campaigns.at(i);
        if (campaign == nullptr) {
            continue;
        }
        if (has_previous_ && i == previous_) {
            continue;
        }
        total += campaign->weight();
    }

    if (total <= 0) {
        return previous_;
    }

    uniform_int_distribution<int> pick(1, total);
    int value = pick(random);
    for (size_t i = 0; i < campaigns.size(); ++i) {
        const Campaign* campaign = campaigns.at(i);
        if (campaign == nullptr || (has_previous_ && i == previous_)) {
            continue;
        }
        value -= campaign->weight();
        if (value <= 0) {
            previous_ = i;
            has_previous_ = true;
            return i;
        }
    }

    return previous_;
}

size_t AdSelector::next(const CampaignStore& campaigns, mt19937& random) {
    if (campaigns.size() <= 1) {
        previous_ = 0;
        has_previous_ = true;
        return 0;
    }

    if (fallback_) {
        return fallback_next(campaigns, random);
    }

    if (position_ >= bag_.size()) {
        refill(campaigns, random);
        if (fallback_) {
            return fallback_next(campaigns, random);
        }
    }
    if (bag_.empty()) {
        return 0;
    }

    size_t chosen = bag_[position_++];
    previous_ = chosen;
    has_previous_ = true;
    return chosen;
}
