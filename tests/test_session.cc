#include <cstddef>
#include <random>

#include "test_helpers.hh"

using namespace std;

void test_session() {
    DataStore data = make_seed_data();
    AppContext context{data};
    context.random.seed(42);

    const size_t views = 1000;
    size_t selected = 0;
    for (size_t i = 0; i < views; ++i) {
        if (select_next(context)) {
            ++selected;
        }
    }

    size_t sum = 0;
    for (size_t i = 0; i < data.customer_count(); ++i) {
        sum += context.statistics.count(data.customer_at(i)->id());
    }

    check(
        selected == views && context.statistics.total() == views && sum == views,
        "select_next updates the statistics"
    );
    check(
        context.billboard_campaign < data.campaign_count(),
        "select_next leaves a valid billboard campaign"
    );

    DataStore empty;
    add_customer(empty, "draft");
    empty.add_campaign(make_campaign("draft", 1000, 0));
    AppContext empty_context{empty};
    check(
        !select_next(empty_context) && empty_context.statistics.total() == 0
            && empty_context.billboard_campaign == empty.campaign_count(),
        "failed selection leaves no statistics"
    );
}
