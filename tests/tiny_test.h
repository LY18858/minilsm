#pragma once

// 极简测试框架：零依赖，单头文件。
// 为什么不用 gtest/catch2：这个项目的卖点是「零依赖可复现」，
// 引入需要下载的第三方库会让评审者多一步，得不偿失。
#include <cstdio>
#include <string>
#include <vector>

namespace tinytest {

struct Case {
  const char* name;
  void (*fn)();
};

inline std::vector<Case>& Registry() {
  static std::vector<Case> r;
  return r;
}

inline int& Checks() {
  static int c = 0;
  return c;
}

inline int& Failures() {
  static int f = 0;
  return f;
}

struct Registrar {
  Registrar(const char* name, void (*fn)()) { Registry().push_back(Case{name, fn}); }
};

inline int RunAll() {
  int failed_cases = 0;
  for (const auto& c : Registry()) {
    const int before = Failures();
    std::printf("[ RUN      ] %s\n", c.name);
    c.fn();
    if (Failures() == before) {
      std::printf("[       OK ] %s\n", c.name);
    } else {
      std::printf("[    FAILED ] %s\n", c.name);
      ++failed_cases;
    }
  }
  std::printf("\n%zu 个用例，%d 处断言，%d 处失败\n", Registry().size(), Checks(), Failures());
  return failed_cases == 0 ? 0 : 1;
}

}  // namespace tinytest

#define TEST(name)                                              \
  static void name();                                           \
  static ::tinytest::Registrar reg_##name(#name, name);         \
  static void name()

#define CHECK(cond)                                                          \
  do {                                                                       \
    ++::tinytest::Checks();                                                  \
    if (!(cond)) {                                                           \
      ++::tinytest::Failures();                                              \
      std::printf("  FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond);          \
    }                                                                        \
  } while (0)

#define CHECK_EQ(actual, expected)                                           \
  do {                                                                       \
    ++::tinytest::Checks();                                                  \
    const auto& a_ = (actual);                                               \
    const auto& e_ = (expected);                                             \
    if (!(a_ == e_)) {                                                       \
      ++::tinytest::Failures();                                              \
      std::printf("  FAIL %s:%d  %s != %s\n", __FILE__, __LINE__, #actual,   \
                  #expected);                                                \
    }                                                                        \
  } while (0)

// 字符串比较单独一个宏：CHECK_EQ 传两个字符串字面量时会退化成指针比较
#define CHECK_STR_EQ(actual, expected)                                       \
  do {                                                                       \
    ++::tinytest::Checks();                                                  \
    const std::string a_(actual);                                            \
    const std::string e_(expected);                                          \
    if (a_ != e_) {                                                          \
      ++::tinytest::Failures();                                              \
      std::printf("  FAIL %s:%d  \"%s\" != \"%s\"\n", __FILE__, __LINE__,    \
                  a_.c_str(), e_.c_str());                                   \
    }                                                                        \
  } while (0)
