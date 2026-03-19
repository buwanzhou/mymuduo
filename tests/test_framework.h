#pragma once

#include <iostream>
#include <string>
#include <vector>
#include <functional>
#include <sstream>

namespace test {

class TestCase {
public:
    TestCase(const std::string& name, std::function<void()> test_func)
        : name_(name), test_func_(test_func) {}
    
    bool run() {
        try {
            test_func_();
            std::cout << "[PASS] " << name_ << std::endl;
            return true;
        } catch (const std::exception& e) {
            std::cout << "[FAIL] " << name_ << ": " << e.what() << std::endl;
            return false;
        } catch (...) {
            std::cout << "[FAIL] " << name_ << ": unknown exception" << std::endl;
            return false;
        }
    }
    
    const std::string& name() const { return name_; }
    
private:
    std::string name_;
    std::function<void()> test_func_;
};

class TestSuite {
public:
    TestSuite(const std::string& name) : name_(name) {}
    
    void add_test(const std::string& name, std::function<void()> test_func) {
        tests_.emplace_back(name, test_func);
    }
    
    const std::string& name() const { return name_; }
    
    int run_all() {
        std::cout << "Running test suite: " << name_ << std::endl;
        std::cout << "===========================================" << std::endl;
        
        int passed = 0;
        int failed = 0;
        
        for (auto& test : tests_) {
            if (test.run()) {
                passed++;
            } else {
                failed++;
            }
        }
        
        std::cout << "===========================================" << std::endl;
        std::cout << "Results: " << passed << " passed, " << failed << " failed" << std::endl;
        
        return failed;
    }
    
private:
    std::string name_;
    std::vector<TestCase> tests_;
};

// 断言宏
#define ASSERT_TRUE(condition) \
    do { \
        if (!(condition)) { \
            std::ostringstream oss; \
            oss << "Assertion failed: " << #condition << " at " << __FILE__ << ":" << __LINE__; \
            throw std::runtime_error(oss.str()); \
        } \
    } while (0)

#define ASSERT_FALSE(condition) ASSERT_TRUE(!(condition))

#define ASSERT_EQ(a, b) \
    do { \
        if ((a) != (b)) { \
            std::ostringstream oss; \
            oss << "Assertion failed: " << #a << " == " << #b << " (" << (a) << " vs " << (b) << ") at " << __FILE__ << ":" << __LINE__; \
            throw std::runtime_error(oss.str()); \
        } \
    } while (0)

#define ASSERT_NE(a, b) \
    do { \
        if ((a) == (b)) { \
            std::ostringstream oss; \
            oss << "Assertion failed: " << #a << " != " << #b << " (" << (a) << " vs " << (b) << ") at " << __FILE__ << ":" << __LINE__; \
            throw std::runtime_error(oss.str()); \
        } \
    } while (0)

#define ASSERT_LT(a, b) \
    do { \
        if (!((a) < (b))) { \
            std::ostringstream oss; \
            oss << "Assertion failed: " << #a << " < " << #b << " (" << (a) << " vs " << (b) << ") at " << __FILE__ << ":" << __LINE__; \
            throw std::runtime_error(oss.str()); \
        } \
    } while (0)

#define ASSERT_GT(a, b) \
    do { \
        if (!((a) > (b))) { \
            std::ostringstream oss; \
            oss << "Assertion failed: " << #a << " > " << #b << " (" << (a) << " vs " << (b) << ") at " << __FILE__ << ":" << __LINE__; \
            throw std::runtime_error(oss.str()); \
        } \
    } while (0)

#define ASSERT_LE(a, b) \
    do { \
        if (!((a) <= (b))) { \
            std::ostringstream oss; \
            oss << "Assertion failed: " << #a << " <= " << #b << " (" << (a) << " vs " << (b) << ") at " << __FILE__ << ":" << __LINE__; \
            throw std::runtime_error(oss.str()); \
        } \
    } while (0)

#define ASSERT_GE(a, b) \
    do { \
        if (!((a) >= (b))) { \
            std::ostringstream oss; \
            oss << "Assertion failed: " << #a << " >= " << #b << " (" << (a) << " vs " << (b) << ") at " << __FILE__ << ":" << __LINE__; \
            throw std::runtime_error(oss.str()); \
        } \
    } while (0)

// 测试宏
#define TEST(test_suite_name, test_name) \
    void test_suite_name##_##test_name##_test(); \
    static bool test_suite_name##_##test_name##_registered = []() { \
        test::get_global_test_suite(#test_suite_name).add_test(#test_name, test_suite_name##_##test_name##_test); \
        return true; \
    }(); \
    void test_suite_name##_##test_name##_test()

// 全局测试套件管理
inline std::vector<TestSuite>& get_global_test_suites() {
    static std::vector<TestSuite> suites;
    return suites;
}

inline TestSuite& get_global_test_suite(const std::string& name) {
    auto& suites = get_global_test_suites();
    for (auto& suite : suites) {
        if (suite.name() == name) {
            return suite;
        }
    }
    suites.emplace_back(name);
    return suites.back();
}

inline int run_all_tests() {
    int total_failed = 0;
    for (auto& suite : get_global_test_suites()) {
        total_failed += suite.run_all();
    }
    return total_failed;
}

} // namespace test