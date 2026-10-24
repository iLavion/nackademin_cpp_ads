#pragma once

#include <cstddef>
#include <random>
#include <string>
#include <vector>

enum class Screen {
    Billboard,
    Admin,
    Create,
    Edit,
    Remove,
    Exit,
};

class Campaign {
    public:
        Campaign(
            std::string name,
            int weight,
            int display_seconds,
            std::vector<std::string> messages
        );

        const std::string& name() const { return name_; }
        int weight() const { return weight_; }
        int display_seconds() const { return display_seconds_; }
        std::size_t message_count() const { return messages_.size(); }
        const std::string& message_at(std::size_t index) const { return messages_.at(index); }

    private:
        std::string name_;
        int weight_;
        int display_seconds_;
        std::vector<std::string> messages_;
};

class CampaignStore {
    public:
        static CampaignStore load();

        void add(const Campaign& campaign) { campaigns_.push_back(campaign); }
        std::size_t size() const { return campaigns_.size(); }
        const Campaign* at(std::size_t index) const {
            if (index >= campaigns_.size()) {
                return nullptr;
            }
            return &campaigns_[index];
        }

    private:
        std::vector<Campaign> campaigns_;
};

enum class Key {
    None,
    Up,
    Down,
    Left,
    Right,
    Enter,
    Back,
    Next,
    Admin,
    Quit,
};

class InputState;
InputState* input_init();
void input_shutdown(InputState* state);
Key input_read();
Key input_read_for(int timeout_ms);

class AppContext {
    public:
        CampaignStore& campaigns;
        std::mt19937 random{std::random_device{}()};
        std::size_t billboard_campaign = 0;
        std::size_t billboard_message = 0;
};

Screen billboard_run(AppContext& context);
Screen admin_run();
Screen create_run();
Screen edit_run(AppContext& context);
Screen remove_run(AppContext& context);

void ui_clear();
void ui_title(const std::string& title);
void ui_item(const std::string& label, bool selected);
void ui_space();
void ui_flush();
