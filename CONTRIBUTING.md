# Contributing / 贡献指南

Keep persistence and domain logic in `src/attendance_system.cpp`; keep terminal
interaction in `src/main.cpp`. / 持久化与领域逻辑放在
`src/attendance_system.cpp`，终端交互保留在 `src/main.cpp`。

Add tests for parsing, CRUD, sorting, statistics, and persistence changes.
提交前运行：

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug -DATTENDANCE_ENABLE_SANITIZERS=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```
