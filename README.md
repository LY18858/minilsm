# minilsm

用 C++17 从零实现的 LSM-Tree 键值存储引擎。目标不是「能跑」，而是**在崩溃、并发和性能上给出可验证的数字**。

> 当前进度：**Milestone 0（内存 KV + 跳表）已完成**，11 个用例 / 30 处断言全绿。

## 现在的状态

```
写入  200,000 条  →  0.392 s   510,719 ops/s
读取  200,000 条  →  0.333 s   600,853 ops/s   （命中 200000/200000）
```

数据来自 `bench/bench_memtable.cc`，20 万条 16 字节随机 key，本机单线程。这是**内存表**的成绩，不是整个存储引擎的成绩——磁盘路径接上之后会重新测，到时候数字会明显下降，那才是真实水平。

## 已经有的东西

| 模块 | 文件 | 说明 |
|---|---|---|
| 跳表 | `src/skiplist.h` | 有序内存表，12 层上限，1/2 概率生长 |
| KV 接口 | `src/db.h` `src/db.cc` | `Put` / `Get` / `Delete` / `Scan`，按最终形态定义 |
| 墓碑 | `src/db.cc` | 删除不摘节点，写入墓碑标记，为后续合并做准备 |
| 测试 | `tests/` | 自研零依赖框架 + 11 个用例 |
| 基准 | `bench/` | 打乱顺序插入，避免测成链表 |

## 编译与运行

零依赖，只要 `g++`（C++17），**不需要 cmake 或 make**：

```bash
bash build.sh        # Windows 用 build.bat
./build/test_db      # 跑测试
./build/bench_memtable
```

## 为什么这样设计

见 [`docs/DESIGN.md`](docs/DESIGN.md)，里面有每个选择的理由和放弃的方案。

## 接下来做什么

见 [`docs/ROADMAP.md`](docs/ROADMAP.md)。下一站是 WAL：让数据在进程被 `kill -9` 之后还能回来。

## 许可

MIT
