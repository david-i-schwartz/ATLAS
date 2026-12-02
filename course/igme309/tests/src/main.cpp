// tests: a headless openFrameworks project (no window, no GPU). Runs every TEST_CASE and exits with the failure count.
// Generate it with the Project Generator like any example; it needs nothing but the igme headers.
#include "ofMain.h"
#include "test.h"

int main() {
    return igme::test::run();
}
