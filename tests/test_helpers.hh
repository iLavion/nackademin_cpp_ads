#pragma once

#include <cstddef>
#include <print>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>

#include "app.hh"

inline int failures = 0;

inline void check(bool condition, const std::string& name) {
    if (condition) {
        std::println("PASS {}", name);
        return;
    }
    std::println("FAIL {}", name);
    ++failures;
}

inline bool
customer_throws(const std::string& id, const std::string& name, const std::string& created_at) {
    try {
        Customer customer(id, name, created_at);
        (void)customer;
        return false;
    } catch (const std::invalid_argument&) {
        return true;
    }
}

inline bool campaign_throws(
    const std::string& customer_id,
    int weight,
    int seconds,
    const std::vector<std::string>& messages
) {
    try {
        Campaign campaign(customer_id, weight, seconds, messages);
        (void)campaign;
        return false;
    } catch (const std::invalid_argument&) {
        return true;
    }
}

inline Campaign make_campaign(const std::string& customer_id, int weight, int messages) {
    std::vector<std::string> list;
    for (int i = 0; i < messages; ++i) {
        list.push_back("message " + std::to_string(i + 1));
    }
    return Campaign(customer_id, weight, 20, list);
}

inline void add_customer(DataStore& data, const std::string& id) {
    data.add_customer(Customer(id, "Customer " + id, "2026-12-14 00:00:00"));
}

inline DataStore make_seed_data() {
    DataStore data;
    add_customer(data, "harry");
    add_customer(data, "anka");
    add_customer(data, "petter");
    add_customer(data, "langben");
    add_customer(data, "egen");
    data.add_campaign(make_campaign("harry", 5000, 3));
    data.add_campaign(make_campaign("anka", 3000, 2));
    data.add_campaign(make_campaign("petter", 1500, 2));
    data.add_campaign(make_campaign("langben", 4000, 2));
    data.add_campaign(make_campaign("egen", 1000, 1));
    return data;
}

inline std::size_t
count_of(const std::unordered_map<std::string, std::size_t>& counts, const std::string& id) {
    std::unordered_map<std::string, std::size_t>::const_iterator entry = counts.find(id);
    if (entry == counts.end()) {
        return 0;
    }
    return entry->second;
}
