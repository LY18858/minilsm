#include <algorithm>
#include <chrono>
#include <cstdio>
#include <random>
#include <string>
#include <vector>

#include "../src/db.h"

namespace {

std::string MakeKey(uint64_t v) {
  // 16 字节定长 key，模拟真实 KV 场景
  char buf[32];
  std::snprintf(buf, sizeof(buf), "usr:%012llu", static_cast<unsigned long long>(v));
  return std::string(buf);
}

double OpsPerSec(size_t n, std::chrono::duration<double> elapsed) {
  return static_cast<double>(n) / elapsed.count();
}

}  // namespace

int main() {
  constexpr size_t kN = 200000;
  DB db;

  std::vector<std::string> keys;
  keys.reserve(kN);
  for (size_t i = 0; i < kN; ++i) {
    keys.push_back(MakeKey(i));
  }
  // 打乱顺序，避免顺序插入把跳表测成链表
  std::mt19937 rng(2026);
  std::shuffle(keys.begin(), keys.end(), rng);

  const auto t0 = std::chrono::steady_clock::now();
  for (size_t i = 0; i < kN; ++i) {
    db.Put(keys[i], "payload-" + std::to_string(i));
  }
  const auto t1 = std::chrono::steady_clock::now();

  size_t hits = 0;
  const auto t2 = std::chrono::steady_clock::now();
  for (size_t i = 0; i < kN; ++i) {
    std::string v;
    if (db.Get(keys[i], &v) == DB::Status::kOk) {
      ++hits;
    }
  }
  const auto t3 = std::chrono::steady_clock::now();

  const auto put_sec = std::chrono::duration<double>(t1 - t0);
  const auto get_sec = std::chrono::duration<double>(t3 - t2);

  std::printf("条目数        : %zu\n", db.Size());
  std::printf("写入耗时      : %.3f s  (%.0f ops/s)\n", put_sec.count(),
              OpsPerSec(kN, put_sec));
  std::printf("读取耗时      : %.3f s  (%.0f ops/s)\n", get_sec.count(),
              OpsPerSec(kN, get_sec));
  std::printf("读取命中      : %zu / %zu\n", hits, kN);
  return hits == kN ? 0 : 1;
}
