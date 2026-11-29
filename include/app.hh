#pragma once

#include <cstddef>
#include <optional>
#include <random>
#include <string>
#include <unordered_map>
#include <vector>

enum class Screen {
    Billboard,
    Admin,
    Customers,
    Campaigns,
    Statistics,
    Options,
    Exit,
};

class Customer {
    public:
        Customer(std::string id, std::string name, std::string created_at);

        const std::string& id() const { return id_; }
        const std::string& name() const { return name_; }
        const std::string& created_at() const { return created_at_; }

    private:
        std::string id_;
        std::string name_;
        std::string created_at_;
};

class Campaign {
    public:
        Campaign(
            std::string customer_id,
            int weight,
            int display_seconds,
            std::vector<std::string> messages
        );

        const std::string& customer_id() const { return customer_id_; }
        int weight() const { return weight_; }
        int display_seconds() const { return display_seconds_; }
        std::size_t message_count() const { return messages_.size(); }
        const std::string& message_at(std::size_t index) const { return messages_.at(index); }

    private:
        std::string customer_id_;
        int weight_;
        int display_seconds_;
        std::vector<std::string> messages_;
};

class Statistics {
    public:
        void record(const std::string& customer_id);
        std::size_t count(const std::string& customer_id) const;
        std::size_t total() const { return total_; }
        void reset();

    private:
        std::unordered_map<std::string, std::size_t> counts_;
        std::size_t total_ = 0;
};

class DataStore {
    public:
        static DataStore load();

        void add_customer(const Customer& customer) { customers_.push_back(customer); }
        void add_campaign(const Campaign& campaign) { campaigns_.push_back(campaign); }
        void create_customer(const std::string& name, std::mt19937& random);
        void update_customer(std::size_t index, const std::string& name);
        void remove_customer(std::size_t index);
        void update_campaign(std::size_t index, const Campaign& campaign);
        void remove_campaign(std::size_t index);
        bool customer_has_campaigns(const std::string& id) const;
        void save() const;
        void reset();

        std::size_t customer_count() const { return customers_.size(); }
        std::size_t campaign_count() const { return campaigns_.size(); }

        const Customer* customer_at(std::size_t index) const {
            if (index >= customers_.size()) {
                return nullptr;
            }
            return &customers_[index];
        }

        const Campaign* campaign_at(std::size_t index) const {
            if (index >= campaigns_.size()) {
                return nullptr;
            }
            return &campaigns_[index];
        }

        const Customer* find_customer(const std::string& id) const;
        std::string customer_name(const std::string& id) const;
        std::size_t customer_message_count(std::size_t index) const;

    private:
        std::vector<Customer> customers_;
        std::vector<Campaign> campaigns_;
        std::string data_path_;
};

class AdSelector {
    public:
        void reset();
        std::optional<std::size_t> next(const DataStore& data, std::mt19937& random);

    private:
        void refill(const DataStore& data, std::mt19937& random);
        std::optional<std::size_t> fallback_next(const DataStore& data, std::mt19937& random);

        std::vector<std::size_t> bag_;
        std::size_t position_ = 0;
        std::string previous_customer_;
        bool has_previous_ = false;
        bool fallback_ = false;
};

enum class Key {
    None,
    Up,
    Down,
    Left,
    Right,
    Enter,
    Backspace,
    Back,
    Next,
    Admin,
    Quit,
};

struct InputEvent {
        Key key = Key::None;
        std::string text;
};

class InputState;
InputState* input_init();
void input_shutdown(InputState* state);
InputEvent input_event();
InputEvent input_event_for(int timeout_ms);
Key input_read();
Key input_read_for(int timeout_ms);

class AppContext {
    public:
        explicit AppContext(DataStore& store) : data(store) {}

        DataStore& data;
        std::mt19937 random{std::random_device{}()};
        AdSelector selector;
        Statistics statistics;
        std::size_t billboard_campaign = 0;
        std::size_t billboard_message = 0;
};

bool select_next(AppContext& context);

Screen billboard_run(AppContext& context);
Screen admin_run();
Screen customers_run(AppContext& context);
Screen campaigns_run(AppContext& context);
Screen statistics_run(AppContext& context);
Screen options_run(AppContext& context);

void ui_clear();
void ui_title(const std::string& title);
void ui_item(const std::string& label, bool selected);
std::optional<std::size_t>
ui_select(const std::string& title, const std::vector<std::string>& labels);
std::vector<std::string> ui_columns(const std::vector<std::vector<std::string>>& rows);
void ui_table(const std::vector<std::vector<std::string>>& rows);
std::optional<std::string>
ui_text_editor(const std::string& title, const std::string& label, const std::string& initial = "");
std::optional<int>
ui_number(const std::string& title, const std::string& label, const std::string& initial = "");
bool ui_confirm(const std::string& title, const std::string& question);
void ui_error(const std::string& message);
void ui_space();
void ui_flush();
