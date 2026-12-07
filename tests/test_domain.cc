#include <random>

#include "test_helpers.hh"

using namespace std;

void test_domain() {
    check(customer_throws("", "name", "time"), "customer rejects empty id");
    check(customer_throws("id", "", "time"), "customer rejects empty name");
    check(customer_throws("id", "name", ""), "customer rejects empty created time");

    check(campaign_throws("id", 0, 20, {"message"}), "campaign rejects zero weight");
    check(campaign_throws("id", 1000, 0, {"message"}), "campaign rejects zero display time");
    check(campaign_throws("id", 1000, 20, {""}), "campaign rejects empty message text");
    check(!campaign_throws("id", 1000, 20, {}), "campaign allows an empty message list");

    Campaign campaign("id", 1000, 20, {"one", "two"});
    check(
        campaign.message_count() == 2 && campaign.message_at(1) == "two",
        "campaign exposes messages"
    );

    DataStore data;
    mt19937 random(1);
    data.create_customer("First", random);
    check(
        data.customer_count() == 1 && data.customer_at(0)->name() == "First",
        "datastore creates a customer"
    );

    string id = data.customer_at(0)->id();
    data.update_customer(0, "Renamed");
    check(data.customer_at(0)->name() == "Renamed", "datastore renames a customer");

    data.add_campaign(make_campaign(id, 1000, 1));
    data.update_campaign(0, make_campaign(id, 2000, 2));
    check(
        data.campaign_at(0)->weight() == 2000 && data.customer_message_count(0) == 2,
        "datastore updates campaigns and message counts"
    );

    data.remove_customer(0);
    check(
        data.customer_count() == 0 && data.campaign_count() == 0,
        "datastore cascade-deletes campaigns"
    );
    check(data.find_customer(id) == nullptr, "datastore forgets the removed customer");

    Statistics statistics;
    statistics.record("a");
    statistics.record("a");
    statistics.record("b");
    check(
        statistics.count("a") == 2 && statistics.count("b") == 1 && statistics.total() == 3,
        "statistics counts views"
    );
    statistics.reset();
    check(statistics.total() == 0 && statistics.count("a") == 0, "statistics reset clears counts");
}
