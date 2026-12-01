#pragma once

#include <cstddef>
#include <string>
#include <utility>
#include <vector>

#include "skiplist.h"

// Milestone 0：纯内存 KV，接口按 LSM 的最终形态定义，
// 后续里程碑把 MemTable 换成 SSTable + WAL 时，上层调用方不用改。
class DB {
 public:
  enum class Status { kOk, kNotFound, kError };

  DB() = default;
  ~DB() = default;
  DB(const DB&) = delete;
  DB& operator=(const DB&) = delete;

  Status Put(const std::string& key, const std::string& value);
  Status Get(const std::string& key, std::string* value) const;
  Status Delete(const std::string& key);

  // 按 key 升序扫描 [begin, end)；end 为空串表示扫到结尾。
  std::vector<std::pair<std::string, std::string>> Scan(
      const std::string& begin, const std::string& end) const;

  size_t Size() const { return live_keys_; }

 private:
  // 墓碑编码：首字节 0x00 = 有效值，0x01 = 已删除，其后为真实 payload
  static constexpr char kAlive = '\x00';
  static constexpr char kDeleted = '\x01';

  static std::string EncodeAlive(const std::string& value);
  static std::string EncodeDeleted();

  SkipList table_;
  size_t live_keys_ = 0;
};
