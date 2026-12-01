#pragma once

#include <cstdint>
#include <random>
#include <string>
#include <vector>

// 跳表：LSM 的 MemTable 使用的有序内存表。
// 设计要点：
//   - 头节点是真实节点（height = kMaxLevel，key 永远最小），省掉大量空指针判断
//   - 层数从 1 开始，每次插入以 1/2 概率向上生长，期望 log n 层
//   - 不支持删除节点：删除由上层 DB 写入墓碑（tombstone）实现，避免并发下指针失效
class SkipList {
 public:
  static constexpr int kMaxLevel = 12;

  explicit SkipList(uint32_t seed = 0x9e3779b9u) : rng_(seed) {}
  ~SkipList() = default;
  SkipList(const SkipList&) = delete;
  SkipList& operator=(const SkipList&) = delete;

  // 插入或覆盖。返回 true 表示新增，false 表示覆盖了已有 key。
  bool Insert(const std::string& key, const std::string& value);

  // 命中返回 true 并写入 value。
  bool Get(const std::string& key, std::string* value) const;

  // 扫描 [begin, end) 的原始条目（含墓碑），按 key 升序。end 为空表示到结尾。
  std::vector<std::pair<std::string, std::string>> RangeScan(
      const std::string& begin, const std::string& end) const;

  size_t Size() const { return count_; }
  int Level() const { return level_; }

 private:
  struct Node {
    std::string key;
    std::string value;
    // next[i] 为第 i 层的后继节点，nullptr 表示该层到头
    std::vector<Node*> next;
    explicit Node(int height) : next(static_cast<size_t>(height), nullptr) {}
  };

  int RandomLevel();

  // 头节点：key 为空串，视为最小值；next 固定 kMaxLevel 层
  Node head_{kMaxLevel};
  std::mt19937 rng_;
  int level_ = 1;
  size_t count_ = 0;
};

inline int SkipList::RandomLevel() {
  int lv = 1;
  while (lv < kMaxLevel && (rng_() & 1u) == 0u) {
    ++lv;
  }
  return lv;
}

inline bool SkipList::Insert(const std::string& key, const std::string& value) {
  // 每层的插入位置。level_ >= 1 保证下面的下降循环至少执行一次，prev[0] 必然被赋值；
  // 初始化成 nullptr 只是为了让编译器确信，并让 -Wmaybe-uninitialized 闭嘴。
  Node* prev[kMaxLevel] = {};
  Node* cur = &head_;

  // 自上而下找每一层的插入位置
  for (int i = level_ - 1; i >= 0; --i) {
    while (cur->next[i] != nullptr && cur->next[i]->key < key) {
      cur = cur->next[i];
    }
    prev[i] = cur;
  }

  // 已存在则覆盖
  Node* candidate = prev[0]->next[0];
  if (candidate != nullptr && candidate->key == key) {
    candidate->value = value;
    return false;
  }

  const int height = RandomLevel();
  if (height > level_) {
    // 新增的层从头部开始，头节点的 next 已经是 kMaxLevel 长度
    for (int i = level_; i < height; ++i) {
      prev[i] = &head_;
    }
    level_ = height;
  }

  Node* node = new Node(height);
  node->key = key;
  node->value = value;
  for (int i = 0; i < height; ++i) {
    node->next[i] = prev[i]->next[i];
    prev[i]->next[i] = node;
  }
  ++count_;
  return true;
}

inline bool SkipList::Get(const std::string& key, std::string* value) const {
  const Node* cur = &head_;
  for (int i = level_ - 1; i >= 0; --i) {
    while (cur->next[i] != nullptr && cur->next[i]->key < key) {
      cur = cur->next[i];
    }
  }
  const Node* found = cur->next[0];
  if (found != nullptr && found->key == key) {
    if (value != nullptr) {
      *value = found->value;
    }
    return true;
  }
  return false;
}

inline std::vector<std::pair<std::string, std::string>> SkipList::RangeScan(
    const std::string& begin, const std::string& end) const {
  std::vector<std::pair<std::string, std::string>> out;

  const Node* cur = &head_;
  for (int i = level_ - 1; i >= 0; --i) {
    while (cur->next[i] != nullptr && cur->next[i]->key < begin) {
      cur = cur->next[i];
    }
  }

  for (const Node* p = cur->next[0]; p != nullptr; p = p->next[0]) {
    if (!end.empty() && !(p->key < end)) {
      break;
    }
    out.emplace_back(p->key, p->value);
  }
  return out;
}

