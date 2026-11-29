#include <algorithm>
#include <array>
#include <cstddef>
#include <ctime>
#include <filesystem>
#include <format>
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

static string make_uuid(mt19937& random) {
    array<unsigned char, 16> bytes{};
    uniform_int_distribution<int> distribution(0, 255);
    for (unsigned char& byte : bytes) {
        byte = static_cast<unsigned char>(distribution(random));
    }
    bytes[6] = static_cast<unsigned char>((bytes[6] & 0x0F) | 0x40);
    bytes[8] = static_cast<unsigned char>((bytes[8] & 0x3F) | 0x80);

    string uuid;
    for (size_t i = 0; i < bytes.size(); ++i) {
        if (i == 4 || i == 6 || i == 8 || i == 10) {
            uuid += '-';
        }
        uuid += format("{:02x}", static_cast<unsigned int>(bytes[i]));
    }
    return uuid;
}

static string current_timestamp() {
    time_t now = time(nullptr);
    tm local = *localtime(&now);
    array<char, 20> buffer{};
    strftime(buffer.data(), buffer.size(), "%Y-%m-%d %H:%M:%S", &local);
    return buffer.data();
}

void DataStore::create_customer(const string& name, mt19937& random) {
    customers_.push_back(Customer(make_uuid(random), name, current_timestamp()));
}

void DataStore::update_customer(size_t index, const string& name) {
    const Customer* customer = customer_at(index);
    if (customer == nullptr) {
        throw out_of_range("customer index out of range");
    }
    customers_[index] = Customer(customer->id(), name, customer->created_at());
}

void DataStore::remove_customer(size_t index) {
    const Customer* customer = customer_at(index);
    if (customer == nullptr) {
        throw out_of_range("customer index out of range");
    }

    string id = customer->id();
    campaigns_.erase(
        remove_if(
            campaigns_.begin(),
            campaigns_.end(),
            [&](const Campaign& campaign) { return campaign.customer_id() == id; }
        ),
        campaigns_.end()
    );
    customers_.erase(customers_.begin() + static_cast<ptrdiff_t>(index));
}

void DataStore::update_campaign(size_t index, const Campaign& campaign) {
    if (index >= campaigns_.size()) {
        throw out_of_range("campaign index out of range");
    }
    campaigns_[index] = campaign;
}

void DataStore::remove_campaign(size_t index) {
    if (index >= campaigns_.size()) {
        throw out_of_range("campaign index out of range");
    }
    campaigns_.erase(campaigns_.begin() + static_cast<ptrdiff_t>(index));
}

bool DataStore::customer_has_campaigns(const string& id) const {
    for (const Campaign& campaign : campaigns_) {
        if (campaign.customer_id() == id) {
            return true;
        }
    }
    return false;
}

void DataStore::save() const {
    nlohmann::json document;
    document["customers"] = nlohmann::json::array();
    for (const Customer& customer : customers_) {
        document["customers"].push_back({
            {"id", customer.id()},
            {"name", customer.name()},
            {"createdAt", customer.created_at()},
        });
    }

    document["campaigns"] = nlohmann::json::array();
    for (const Campaign& campaign : campaigns_) {
        nlohmann::json messages = nlohmann::json::array();
        for (size_t i = 0; i < campaign.message_count(); ++i) {
            messages.push_back(campaign.message_at(i));
        }
        document["campaigns"].push_back({
            {"customerId", campaign.customer_id()},
            {"weight", campaign.weight()},
            {"displaySeconds", campaign.display_seconds()},
            {"messages", std::move(messages)},
        });
    }

    ofstream file(data_path_);
    if (!file) {
        throw runtime_error("could not open " + data_path_ + " for writing");
    }
    file << document.dump(4) << '\n';
    if (!file) {
        throw runtime_error("could not write " + data_path_);
    }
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
        if (!document.contains("customers") || !document.contains("campaigns")) {
            throw runtime_error(
                "expected customers and campaigns arrays; delete data.json to reseed"
            );
        }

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

void DataStore::reset() {
    fs::path seed_path = find_seed_file(executable_directory());
    DataStore fresh = load_file(seed_path);

    error_code error;
    fs::copy_file(seed_path, fs::path(data_path_), fs::copy_options::overwrite_existing, error);
    if (error) {
        throw runtime_error("could not reset " + data_path_ + ": " + error.message());
    }

    fresh.data_path_ = data_path_;
    *this = std::move(fresh);
}

DataStore DataStore::load() {
    fs::path executable_dir = executable_directory();

    fs::path seed_path;
    bool has_seed = false;
    try {
        seed_path = find_seed_file(executable_dir);
        has_seed = true;
    } catch (const runtime_error&) {}

    fs::path root = has_seed ? seed_path.parent_path().parent_path() : executable_dir;
    fs::path data_dir = root / ".tmp";
    fs::path data_path = data_dir / "data.json";

    error_code error;
    fs::create_directories(data_dir, error);
    if (error) {
        throw runtime_error("could not create " + data_dir.string() + ": " + error.message());
    }

    if (!fs::is_regular_file(data_path)) {
        fs::path root_legacy = root / "data.json";
        fs::path exe_legacy = executable_dir / "data.json";
        error_code copy_error;

        if (fs::is_regular_file(root_legacy)) {
            if (!fs::copy_file(root_legacy, data_path, fs::copy_options::none, copy_error)) {
                throw runtime_error(
                    "could not copy " + root_legacy.string() + " to " + data_path.string() + ": "
                    + copy_error.message()
                );
            }
            fs::remove(root_legacy, copy_error);
        } else if (fs::is_regular_file(exe_legacy)) {
            if (!fs::copy_file(exe_legacy, data_path, fs::copy_options::none, copy_error)) {
                throw runtime_error(
                    "could not copy " + exe_legacy.string() + " to " + data_path.string() + ": "
                    + copy_error.message()
                );
            }
        } else if (has_seed) {
            if (!fs::copy_file(seed_path, data_path, fs::copy_options::none, copy_error)) {
                throw runtime_error(
                    "could not create " + data_path.string() + " from " + seed_path.string() + ": "
                    + copy_error.message()
                );
            }
        } else {
            throw runtime_error("could not find seed file data/seed.json");
        }
    }

    DataStore store = load_file(data_path);
    store.data_path_ = data_path.string();
    return store;
}
