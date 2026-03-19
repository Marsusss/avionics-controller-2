#ifndef TEST_FRAMEWORK_H
#define TEST_FRAMEWORK_H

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
