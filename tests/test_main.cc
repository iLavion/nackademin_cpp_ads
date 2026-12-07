#include <print>

#include "test_helpers.hh"

void test_domain();
void test_selection();
void test_session();

int main() {
    test_domain();
    test_selection();
    test_session();

    if (failures == 0) {
        std::println("All tests passed.");
        return 0;
    }

    std::println("{} test(s) failed.", failures);
    return 1;
}
