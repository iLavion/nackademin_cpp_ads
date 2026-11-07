#include <filesystem>
#include <fstream>
#include <nlohmann/json.hpp>
#include <stdexcept>
#include <string>
#include <system_error>
#include <unordered_set>
#include <utility>
#include <vector>

#include "app.hh"

using namespace std;
namespace fs = std::filesystem;

Customer::Customer(string id, string name, string created_at)
    : id_(std::move(id)), name_(std::move(name)), created_at_(std::move(created_at)) {
    if (id_.empty()) {
        throw invalid_argument("customer id must not be empty");
    }
    if (name_.empty()) {
        throw invalid_argument("customer name must not be empty");
    }
    if (created_at_.empty()) {
        throw invalid_argument("customer created time must not be empty");
    }
}

// clang-format off
Campaign::Campaign(
    string customer_id,
    int weight,
    int display_seconds,
    vector<string> messages
) : customer_id_(std::move(customer_id)), weight_(weight), display_seconds_(display_seconds),
    messages_(std::move(messages))
{
    if (customer_id_.empty()) {
        throw invalid_argument("campaign customer must not be empty");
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
// clang-format on

const Customer* DataStore::find_customer(const string& id) const {
    for (const Customer& customer : customers_) {
        if (customer.id() == id) {
            return &customer;
        }
    }
    return nullptr;
}

string DataStore::customer_name(const string& id) const {
    const Customer* customer = find_customer(id);
    return customer == nullptr ? "Unknown customer" : customer->name();
}

size_t DataStore::customer_message_count(size_t index) const {
    const Customer* customer = customer_at(index);
    if (customer == nullptr) {
        return 0;
    }

    size_t count = 0;
    for (const Campaign& campaign : campaigns_) {
        if (campaign.customer_id() == customer->id()) {
            count += campaign.message_count();
        }
    }
    return count;
}

static fs::path executable_directory() {
    error_code error;
    fs::path executable = fs::read_symlink("/proc/self/exe", error);
    if (error) {
        return fs::current_path();
    }
    return executable.parent_path();
}

static fs::path find_seed_file(const fs::path& executable_dir) {
    fs::path directory = executable_dir;
    for (;;) {
        fs::path candidate = directory / "data" / "seed.json";
        if (fs::is_regular_file(candidate)) {
            return candidate;
        }

        fs::path parent = directory.parent_path();
        if (parent.empty() || parent == directory) {
            break;
        }
        directory = parent;
    }

    fs::path candidate = fs::current_path() / "data" / "seed.json";
    if (fs::is_regular_file(candidate)) {
        return candidate;
    }

    throw runtime_error("could not find seed file data/seed.json");
}

static Customer customer_from_json(const nlohmann::json& item) {
    return Customer(
        item.at("id").get<string>(),
        item.at("name").get<string>(),
        item.at("createdAt").get<string>()
    );
}

static Campaign campaign_from_json(const nlohmann::json& item) {
    return Campaign(
        item.at("customerId").get<string>(),
        item.at("weight").get<int>(),
        item.value("displaySeconds", 20),
        item.at("messages").get<vector<string>>()
    );
}

static DataStore load_file(const fs::path& path) {
    ifstream file(path);
    if (!file) {
        throw runtime_error("could not open " + path.string());
    }

    try {
        nlohmann::json document = nlohmann::json::parse(file);
        const nlohmann::json& customers = document.at("customers");
        const nlohmann::json& campaigns = document.at("campaigns");
        if (!customers.is_array() || !campaigns.is_array()) {
            throw runtime_error("expected customers and campaigns arrays");
        }

        DataStore store;
        unordered_set<string> ids;
        for (size_t index = 0; index < customers.size(); ++index) {
            try {
                Customer customer = customer_from_json(customers[index]);
                if (!ids.insert(customer.id()).second) {
                    throw runtime_error("duplicate customer id");
                }
                store.add_customer(customer);
            } catch (const exception& error) {
                throw runtime_error("customer " + to_string(index) + ": " + error.what());
            }
        }

        for (size_t index = 0; index < campaigns.size(); ++index) {
            try {
                Campaign campaign = campaign_from_json(campaigns[index]);
                if (store.find_customer(campaign.customer_id()) == nullptr) {
                    throw runtime_error("unknown customerId");
                }
                store.add_campaign(campaign);
            } catch (const exception& error) {
                throw runtime_error("campaign " + to_string(index) + ": " + error.what());
            }
        }

        return store;
    } catch (const exception& error) {
        throw runtime_error(path.string() + ": " + error.what());
    }
}

DataStore DataStore::load() {
    fs::path executable_dir = executable_directory();
    fs::path data_path = executable_dir / "data.json";

    if (!fs::is_regular_file(data_path)) {
        fs::path seed_path = find_seed_file(executable_dir);
        error_code error;
        if (!fs::copy_file(seed_path, data_path, fs::copy_options::none, error)) {
            throw runtime_error(
                "could not create " + data_path.string() + " from " + seed_path.string() + ": "
                + error.message()
            );
        }
    }

    return load_file(data_path);
}
