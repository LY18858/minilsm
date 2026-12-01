#include <string>
#include <vector>

#include "../src/db.h"
#include "tiny_test.h"

TEST(PutThenGet) {
  DB db;
  CHECK_EQ(db.Put("name", "ly"), DB::Status::kOk);

  std::string got;
  CHECK_EQ(db.Get("name", &got), DB::Status::kOk);
  CHECK_STR_EQ(got, "ly");
}

TEST(GetMissingKeyReturnsNotFound) {
  DB db;
  std::string got;
  CHECK_EQ(db.Get("nobody", &got), DB::Status::kNotFound);
}

TEST(OverwriteKeepsLatestValue) {
  DB db;
  db.Put("k", "v1");
  db.Put("k", "v2");

  std::string got;
  CHECK_EQ(db.Get("k", &got), DB::Status::kOk);
  CHECK_STR_EQ(got, "v2");
  CHECK_EQ(db.Size(), static_cast<size_t>(1));
}

TEST(DeleteMakesKeyInvisible) {
  DB db;
  db.Put("k", "v");
  CHECK_EQ(db.Delete("k"), DB::Status::kOk);

  std::string got;
  CHECK_EQ(db.Get("k", &got), DB::Status::kNotFound);
  CHECK_EQ(db.Size(), static_cast<size_t>(0));
}

TEST(DeleteMissingKeyIsNotFound) {
  DB db;
  CHECK_EQ(db.Delete("ghost"), DB::Status::kNotFound);
}

TEST(PutAfterDeleteRevivesKey) {
  DB db;
  db.Put("k", "v1");
  db.Delete("k");
  db.Put("k", "v2");

  std::string got;
  CHECK_EQ(db.Get("k", &got), DB::Status::kOk);
  CHECK_STR_EQ(got, "v2");
  CHECK_EQ(db.Size(), static_cast<size_t>(1));
}

TEST(EmptyKeyRejected) {
  DB db;
  CHECK_EQ(db.Put("", "v"), DB::Status::kError);
  CHECK_EQ(db.Delete(""), DB::Status::kError);
}

TEST(EmptyValueIsDistinctFromMissing) {
  DB db;
  db.Put("k", "");

  std::string got = "sentinel";
  CHECK_EQ(db.Get("k", &got), DB::Status::kOk);
  CHECK_STR_EQ(got, "");
}

TEST(ScanReturnsSortedLiveKeysOnly) {
  DB db;
  db.Put("c", "3");
  db.Put("a", "1");
  db.Put("b", "2");
  db.Put("d", "4");
  db.Delete("b");

  auto rows = db.Scan("", "");
  CHECK_EQ(rows.size(), static_cast<size_t>(3));
  CHECK_STR_EQ(rows[0].first, "a");
  CHECK_STR_EQ(rows[1].first, "c");
  CHECK_STR_EQ(rows[2].first, "d");
}

TEST(ScanRespectsRangeBounds) {
  DB db;
  for (const char* k : {"a", "b", "c", "d", "e"}) {
    db.Put(k, "x");
  }

  auto rows = db.Scan("b", "e");  // [b, e)
  CHECK_EQ(rows.size(), static_cast<size_t>(3));
  CHECK_STR_EQ(rows.front().first, "b");
  CHECK_STR_EQ(rows.back().first, "d");
}

TEST(ManyKeysStaySorted) {
  DB db;
  const int n = 2000;
  for (int i = 0; i < n; ++i) {
    char buf[32];
    std::snprintf(buf, sizeof(buf), "key%05d", i);
    db.Put(buf, std::to_string(i));
  }
  CHECK_EQ(db.Size(), static_cast<size_t>(n));

  auto rows = db.Scan("", "");
  CHECK_EQ(rows.size(), static_cast<size_t>(n));

  bool sorted = true;
  for (size_t i = 1; i < rows.size(); ++i) {
    if (!(rows[i - 1].first < rows[i].first)) {
      sorted = false;
    }
  }
  CHECK(sorted);
  CHECK_STR_EQ(rows.front().second, "0");
  CHECK_STR_EQ(rows.back().second, std::to_string(n - 1));
}

int main() { return tinytest::RunAll(); }
