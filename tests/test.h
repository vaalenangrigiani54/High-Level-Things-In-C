#ifndef TEST_H
#define TEST_H

#include <stdio.h>
#include <stdbool.h>

static int test_checks = 0;
static int test_failures = 0;


static bool test_check(bool passed, const char* file, int line, const char* condition) {
    test_checks++;

    if (!passed) {
        test_failures++;
        fprintf(stderr, "    FAIL %s:%d: %s\n", file, line, condition);
    }

    return passed;
}


// Reports the failure and keeps going
#define CHECK(condition) test_check((condition), __FILE__, __LINE__, #condition)

// Reports the failure and stops the current test (use it when the next lines depend on it)
#define REQUIRE(condition) \
    if (!CHECK(condition)) return

#define RUN_TEST(test_function) do { \
    int failuresBefore = test_failures; \
    test_function(); \
    printf("  %s %s\n", (test_failures == failuresBefore) ? "ok  " : "FAIL", #test_function); \
} while (0)

#define TEST_RESULT() \
    (printf("  %d checks, %d failed\n", test_checks, test_failures), (test_failures == 0) ? 0 : 1)


#endif // TEST_H
