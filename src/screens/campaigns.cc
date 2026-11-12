#include <cstddef>
#include <exception>
#include <numeric>
#include <optional>
#include <print>
#include <string>
#include <vector>

#include "app.hh"

using namespace std;

enum class MessageAction {
    Create,
    Edit,
    Delete,
};

static vector<vector<string>> campaign_rows(const DataStore& data) {
    int divisor = 0;
    for (size_t i = 0; i < data.campaign_count(); ++i) {
        const Campaign* campaign = data.campaign_at(i);
        if (campaign != nullptr && campaign->message_count() > 0) {
            divisor = divisor == 0 ? campaign->weight() : gcd(divisor, campaign->weight());
        }
    }

    vector<vector<string>> rows;
    for (size_t i = 0; i < data.campaign_count(); ++i) {
        const Campaign* campaign = data.campaign_at(i);
        if (campaign == nullptr) {
            continue;
        }
        int quota = campaign->message_count() > 0 && divisor > 0 ? campaign->weight() / divisor : 0;
        rows.push_back({
            data.customer_name(campaign->customer_id()),
            to_string(quota) + "q (" + to_string(campaign->weight()) + "w)",
            to_string(campaign->display_seconds()) + "s",
            to_string(campaign->message_count()) + " msg",
        });
    }
    return rows;
}

static vector<string> campaign_messages(const Campaign& campaign) {
    vector<string> messages;
    for (size_t i = 0; i < campaign.message_count(); ++i) {
        messages.push_back(campaign.message_at(i));
    }
    return messages;
}

static vector<string> message_labels(const vector<string>& messages) {
    vector<string> labels;
    for (size_t i = 0; i < messages.size(); ++i) {
        labels.push_back(to_string(i + 1) + ". " + messages[i]);
    }
    return labels;
}

static void persist(AppContext& context) {
    context.selector.reset();
    try {
        context.data.save();
    } catch (const exception& error) {
        ui_error(error.what());
    }
}

static optional<Campaign> read_campaign(
    const string& title,
    const string& customer_id,
    int weight,
    int seconds,
    const vector<string>& messages
) {
    optional<int> new_weight = ui_number(title, "Weight:", weight > 0 ? to_string(weight) : "");
    if (!new_weight) {
        return nullopt;
    }

    optional<int> new_seconds = ui_number(title, "Display time (seconds):", to_string(seconds));
    if (!new_seconds) {
        return nullopt;
    }

    return Campaign(customer_id, *new_weight, *new_seconds, messages);
}

static void replace_messages(AppContext& context, size_t index, const vector<string>& messages) {
    const Campaign* campaign = context.data.campaign_at(index);
    if (campaign == nullptr) {
        return;
    }

    context.data.update_campaign(
        index,
        Campaign(campaign->customer_id(), campaign->weight(), campaign->display_seconds(), messages)
    );
    persist(context);
}

static void message_action(AppContext& context, size_t index, MessageAction action) {
    const Campaign* campaign = context.data.campaign_at(index);
    if (campaign == nullptr) {
        return;
    }

    vector<string> messages = campaign_messages(*campaign);

    if (action == MessageAction::Create) {
        optional<string> message = ui_text_editor("Create message", "Message:");
        if (!message) {
            return;
        }
        if (message->empty()) {
            ui_error("Message must not be empty.");
            return;
        }
        messages.push_back(*message);
        replace_messages(context, index, messages);
        return;
    }

    if (messages.empty()) {
        ui_error("No messages.");
        return;
    }

    optional<size_t> selected = ui_select(
        action == MessageAction::Edit ? "Edit message" : "Delete message",
        message_labels(messages)
    );
    if (!selected) {
        return;
    }

    if (action == MessageAction::Edit) {
        optional<string> message = ui_text_editor("Edit message", "Message:", messages[*selected]);
        if (!message) {
            return;
        }
        if (message->empty()) {
            ui_error("Message must not be empty.");
            return;
        }
        messages[*selected] = *message;
    } else {
        if (!ui_confirm("Delete message", "Delete \"" + messages[*selected] + "\"?")) {
            return;
        }
        messages.erase(messages.begin() + static_cast<ptrdiff_t>(*selected));
    }

    replace_messages(context, index, messages);
}

static void edit_campaign_fields(AppContext& context, size_t index) {
    const Campaign* campaign = context.data.campaign_at(index);
    if (campaign == nullptr) {
        return;
    }

    optional<Campaign> updated = read_campaign(
        "Edit campaign",
        campaign->customer_id(),
        campaign->weight(),
        campaign->display_seconds(),
        campaign_messages(*campaign)
    );
    if (!updated) {
        return;
    }

    context.data.update_campaign(index, *updated);
    persist(context);
}

static void campaign_detail(AppContext& context, size_t index) {
    size_t selected = 0;

    for (;;) {
        const Campaign* campaign = context.data.campaign_at(index);
        if (campaign == nullptr) {
            return;
        }

        bool has_messages = campaign->message_count() > 0;
        size_t edit_field = has_messages ? 3 : 1;
        size_t back = has_messages ? 4 : 2;
        size_t item_count = has_messages ? 5 : 3;
        if (selected >= item_count) {
            selected = 0;
        }

        ui_clear();
        ui_title(context.data.customer_name(campaign->customer_id()));

        if (has_messages) {
            vector<vector<string>> rows;
            for (size_t i = 0; i < campaign->message_count(); ++i) {
                rows.push_back({campaign->message_at(i)});
            }
            ui_table(rows);
        } else {
            println("    No messages.");
        }

        ui_space();
        ui_item("Create new message", selected == 0);
        if (has_messages) {
            ui_item("Edit message", selected == 1);
            ui_item("Delete message", selected == 2);
        }
        ui_space();
        ui_item("Edit campaign", selected == edit_field);
        ui_item("Go back", selected == back);
        ui_flush();

        Key key = input_read();
        if (key == Key::Up) {
            selected = (selected + item_count - 1) % item_count;
        } else if (key == Key::Down) {
            selected = (selected + 1) % item_count;
        } else if (key == Key::Back || key == Key::Quit) {
            return;
        } else if (key == Key::Enter) {
            if (selected == 0) {
                message_action(context, index, MessageAction::Create);
            } else if (has_messages && selected == 1) {
                message_action(context, index, MessageAction::Edit);
            } else if (has_messages && selected == 2) {
                message_action(context, index, MessageAction::Delete);
            } else if (selected == edit_field) {
                edit_campaign_fields(context, index);
            } else {
                return;
            }
        }
    }
}

static void create_campaign(AppContext& context) {
    if (context.data.customer_count() == 0) {
        ui_error("Create a customer first.");
        return;
    }

    vector<string> names;
    for (size_t i = 0; i < context.data.customer_count(); ++i) {
        names.push_back(context.data.customer_at(i)->name());
    }

    optional<size_t> index = ui_select("Select customer", names);
    if (!index) {
        return;
    }

    const Customer* customer = context.data.customer_at(*index);
    if (customer == nullptr) {
        return;
    }

    optional<Campaign> campaign = read_campaign("Create campaign", customer->id(), 0, 20, {});
    if (!campaign) {
        return;
    }

    context.data.add_campaign(*campaign);
    persist(context);
}

static void remove_campaign(AppContext& context) {
    if (context.data.campaign_count() == 0) {
        ui_error("No campaigns to remove.");
        return;
    }

    optional<size_t> index = ui_select("Remove campaign", ui_columns(campaign_rows(context.data)));
    if (!index) {
        return;
    }

    const Campaign* campaign = context.data.campaign_at(*index);
    if (campaign == nullptr) {
        return;
    }

    string question =
        "Remove the campaign for \"" + context.data.customer_name(campaign->customer_id()) + "\"?";
    if (!ui_confirm("Remove campaign", question)) {
        return;
    }

    context.data.remove_campaign(*index);
    persist(context);
}

Screen campaigns_run(AppContext& context) {
    size_t selected = 0;

    for (;;) {
        size_t count = context.data.campaign_count();
        size_t create = count;
        size_t remove = count + 1;
        size_t back = count + 2;
        size_t item_count = count + 3;
        if (selected >= item_count) {
            selected = 0;
        }

        vector<string> labels;
        if (count > 0) {
            labels = ui_columns(campaign_rows(context.data));
        }

        ui_clear();
        ui_title("Campaigns");
        if (count == 0) {
            println("    No campaigns.");
        } else {
            for (size_t i = 0; i < count; ++i) {
                ui_item(labels[i], selected == i);
            }
        }

        ui_space();
        ui_item("Create new campaign", selected == create);
        ui_item("Remove campaign", selected == remove);
        ui_space();
        ui_item("Go back", selected == back);
        ui_flush();

        Key key = input_read();
        if (key == Key::Up) {
            selected = (selected + item_count - 1) % item_count;
        } else if (key == Key::Down) {
            selected = (selected + 1) % item_count;
        } else if (key == Key::Back) {
            return Screen::Admin;
        } else if (key == Key::Quit) {
            return Screen::Exit;
        } else if (key == Key::Enter) {
            if (selected < count) {
                campaign_detail(context, selected);
            } else if (selected == create) {
                create_campaign(context);
            } else if (selected == remove) {
                remove_campaign(context);
            } else {
                return Screen::Admin;
            }
        }
    }
}
