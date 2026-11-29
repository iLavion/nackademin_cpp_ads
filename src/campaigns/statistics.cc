#include <cstddef>
#include <string>
#include <unordered_map>

#include "app.hh"

using namespace std;

void Statistics::record(const string& customer_id) {
    ++counts_[customer_id];
    ++total_;
}

size_t Statistics::count(const string& customer_id) const {
    unordered_map<string, size_t>::const_iterator entry = counts_.find(customer_id);
    if (entry == counts_.end()) {
        return 0;
    }
    return entry->second;
}

void Statistics::reset() {
    counts_.clear();
    total_ = 0;
}
