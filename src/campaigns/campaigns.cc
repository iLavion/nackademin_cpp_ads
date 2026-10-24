#include <filesystem>
#include <fstream>
#include <nlohmann/json.hpp>
#include <stdexcept>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

#include "app.hh"

using namespace std;
namespace fs = std::filesystem;

// clang-format off
Campaign::Campaign(
    string name,
    int weight,
    int display_seconds,
    vector<string> messages
) : name_(std::move(name)), weight_(weight), display_seconds_(display_seconds),
    messages_(std::move(messages))
{
    if (name_.empty())         throw invalid_argument("campaign name must not be empty");
    if (weight_ <= 0)          throw invalid_argument("campaign weight must be greater than zero");
    if (display_seconds_ <= 0) throw invalid_argument("display time must be greater than zero");
    if (messages_.empty())     throw invalid_argument("campaign must have at least one message");
    for (const string& message : messages_) {
        if (message.empty())   throw invalid_argument("campaign messages must not be empty");
    }
}
// clang-format on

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
        fs::path candidate = directory / "data" / "campaigns.json";
        if (fs::is_regular_file(candidate)) {
            return candidate;
        }

        fs::path parent = directory.parent_path();
        if (parent.empty() || parent == directory) {
            break;
        }
        directory = parent;
    }

    fs::path candidate = fs::current_path() / "data" / "campaigns.json";
    if (fs::is_regular_file(candidate)) {
        return candidate;
    }

    throw runtime_error("could not find seed file data/campaigns.json");
}

static Campaign campaign_from_json(const nlohmann::json& item) {
    return Campaign(
        item.at("name").get<string>(),
        item.at("weight").get<int>(),
        item.value("displaySeconds", 20),
        item.at("messages").get<vector<string>>()
    );
}

static CampaignStore load_file(const fs::path& path) {
    ifstream file(path);
    if (!file) {
        throw runtime_error("could not open " + path.string());
    }

    try {
        nlohmann::json document = nlohmann::json::parse(file);
        const nlohmann::json& campaigns = document.at("campaigns");
        if (!campaigns.is_array() || campaigns.empty()) {
            throw runtime_error("expected a non-empty campaigns array");
        }

        CampaignStore store;
        for (size_t index = 0; index < campaigns.size(); ++index) {
            try {
                store.add(campaign_from_json(campaigns[index]));
            } catch (const exception& error) {
                throw runtime_error("campaign " + to_string(index) + ": " + error.what());
            }
        }
        return store;
    } catch (const exception& error) {
        throw runtime_error(path.string() + ": " + error.what());
    }
}

CampaignStore CampaignStore::load() {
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
