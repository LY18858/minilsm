#include "db.h"

std::string DB::EncodeAlive(const std::string& value) {
  std::string out;
  out.reserve(value.size() + 1);
  out.push_back(kAlive);
  out.append(value);
  return out;
}

std::string DB::EncodeDeleted() { return std::string(1, kDeleted); }

DB::Status DB::Put(const std::string& key, const std::string& value) {
  if (key.empty()) {
    return Status::kError;  // 空 key 不合法，避免与扫描边界混淆
  }

  std::string old_raw;
  const bool existed = table_.Get(key, &old_raw);
  const bool was_alive = existed && !old_raw.empty() && old_raw[0] == kAlive;

  table_.Insert(key, EncodeAlive(value));
  if (!was_alive) {
    ++live_keys_;
  }
  return Status::kOk;
}

DB::Status DB::Get(const std::string& key, std::string* value) const {
  std::string raw;
  if (!table_.Get(key, &raw) || raw.empty()) {
    return Status::kNotFound;
  }
  if (raw[0] == kDeleted) {
    return Status::kNotFound;  // 墓碑：逻辑上已删除
  }
  if (value != nullptr) {
    value->assign(raw, 1, raw.size() - 1);
  }
  return Status::kOk;
}

DB::Status DB::Delete(const std::string& key) {
  if (key.empty()) {
    return Status::kError;
  }

  std::string old_raw;
  const bool existed = table_.Get(key, &old_raw);
  const bool was_alive = existed && !old_raw.empty() && old_raw[0] == kAlive;

  if (!was_alive) {
    return Status::kNotFound;  // 不存在或已删除，不做无效写
  }

  table_.Insert(key, EncodeDeleted());
  --live_keys_;
  return Status::kOk;
}

std::vector<std::pair<std::string, std::string>> DB::Scan(
    const std::string& begin, const std::string& end) const {
  std::vector<std::pair<std::string, std::string>> out;
  for (auto& entry : table_.RangeScan(begin, end)) {
    if (entry.second.empty() || entry.second[0] == kDeleted) {
      continue;  // 跳过墓碑
    }
    out.emplace_back(entry.first, entry.second.substr(1));
  }
  return out;
}
