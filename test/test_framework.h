#ifndef TEST_FRAMEWORK_H
#define TEST_FRAMEWORK_H

#include <cmath>
#include <iostream>
#include <string>

// Simple test framework macros
#define TEST(name) void name()

#define ASSERT_EQ(expected, actual)                                                                          \
    if ((expected) != (actual)) {                                                                            \
        std::cerr << "FAILED: " << __FILE__ << ":" << __LINE__ << " Expected " << (expected) << " but got "  \
                  << (actual) << std::endl;                                                                  \
        return;                                                                                              \
    }

#define ASSERT_NE(not_expected, actual)                                                                      \
    if ((not_expected) == (actual)) {                                                                        \
        std::cerr << "FAILED: " << __FILE__ << ":" << __LINE__ << " Expected not " << (not_expected)         \
                  << " but got " << (actual) << std::endl;                                                   \
        return;                                                                                              \
    }

#define ASSERT_LT(a, b)                                                                                      \
    if (!((a) < (b))) {                                                                                      \
        std::cerr << "FAILED: " << __FILE__ << ":" << __LINE__ << " Expected " << (a) << " < " << (b)        \
                  << std::endl;                                                                              \
        return;                                                                                              \
    }

#define ASSERT_GT(a, b)                                                                                      \
    if (!((a) > (b))) {                                                                                      \
        std::cerr << "FAILED: " << __FILE__ << ":" << __LINE__ << " Expected " << (a) << " > " << (b)        \
                  << std::endl;                                                                              \
        return;                                                                                              \
    }

#define ASSERT_NEAR(expected, actual, tolerance)                                                             \
    if (std::abs((expected) - (actual)) > (tolerance)) {                                                     \
        std::cerr << "FAILED: " << __FILE__ << ":" << __LINE__ << " Expected " << (expected) << " ± "       \
                  << (tolerance) << " but got " << (actual) << std::endl;                                    \
        return;                                                                                              \
    }

#define ASSERT_TRUE(condition)                                                                               \
    if (!(condition)) {                                                                                      \
        std::cerr << "FAILED: " << __FILE__ << ":" << __LINE__ << " Condition failed: " << #condition        \
                  << std::endl;                                                                              \
        return;                                                                                              \
    }

#define ASSERT_CONTAINS(str, substr)                                                                         \
    if ((str).find(substr) == std::string::npos) {                                                           \
        std::cerr << "FAILED: " << __FILE__ << ":" << __LINE__ << " String \"" << (str)                      \
                  << "\" does not contain \"" << (substr) << "\"" << std::endl;                              \
        return;                                                                                              \
    }

#define RUN_TEST(test)                                                                                       \
    std::cout << "Running " << #test << "... ";                                                              \
    test();                                                                                                  \
    std::cout << "PASSED" << std::endl;

#endif // TEST_FRAMEWORK_H
