# Student Attendance System / 大学生考勤系统

[![CI](https://github.com/dongtingshuo/student-attendance-system/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/dongtingshuo/student-attendance-system/actions/workflows/ci.yml)
[![Docs](https://github.com/dongtingshuo/student-attendance-system/actions/workflows/docs.yml/badge.svg?branch=main)](https://github.com/dongtingshuo/student-attendance-system/actions/workflows/docs.yml)
[![Language: C++14](https://img.shields.io/badge/language-C%2B%2B14-315b4a.svg)](CMakeLists.txt)
[![License: MIT](https://img.shields.io/badge/license-MIT-315b4a.svg)](LICENSE)
[![CMake build](https://img.shields.io/badge/CMake-build-064F8C?logo=cmake&logoColor=white)](CMakeLists.txt)

[![Compilers](https://img.shields.io/badge/Compilers-GCC%20%2F%20Clang-334155?style=flat)](.github/workflows/ci.yml)
[![Tests](https://img.shields.io/badge/Tests-CTest-064F8C?style=flat)](.github/workflows/ci.yml)
[![Sanitizers](https://img.shields.io/badge/Sanitizers-ASan%20%2F%20UBSan-334155?style=flat)](.github/workflows/ci.yml)
![Interface](https://img.shields.io/badge/Interface-CLI-334155?style=flat)
[![Storage](https://img.shields.io/badge/Storage-Text%20files-334155?style=flat)](data/)

English | 中文

## Overview / 项目简介

**EN**: A C++ console-based student attendance management system. It supports record creation, search, update, deletion, sorting, statistics, and file-based persistence.

**中文**：一个基于 C++ 的控制台学生考勤系统，支持增删改查、排序、统计与文件持久化。

## Features / 功能

- Add, search, update, and delete attendance records. / 新增、查找、修改、删除考勤记录。
- Query and sort by student ID, name, attendance date, or class. / 按学号、姓名、考勤日期或班级查询与排序。
- Generate summary reports in the console. / 在控制台生成汇总报表。
- Read and save data through text-file persistence. / 通过文本文件持久化读取与保存数据。

## Project Structure / 目录结构

- `src/`: main source code / 主程序源码
- `include/`: headers / 头文件
- `data/`: sample data and runtime data files / 示例数据与运行时数据文件

## Build & Run / 构建与运行

Using CMake / 使用 CMake：

```bash
cmake -S . -B build
cmake --build build
./build/student-attendance-system
```

Using g++ / 使用 g++：

```bash
g++ -std=c++14 -Wall -Wextra -Wpedantic -Iinclude \
  src/main.cpp src/attendance_system.cpp -o student-attendance-system
./student-attendance-system
```

Keep the working directory at the repository root so the program can read and write `data/student_data.txt`. / 运行时请保持工作目录在仓库根目录，以便正确读写 `data/student_data.txt`。

## Attendance Symbols / 考勤符号

- Present / 出勤：`√`
- Absent / 旷课：`X`
- Personal leave / 事假：`△`
- Sick leave / 病假：`○`
- Late / 迟到：`+`
- Leave early / 早退：`-`

## Data File / 数据文件

The program reads and writes tab-separated data in `data/student_data.txt` by default. / 程序默认读写 `data/student_data.txt`，文件为制表符分隔的文本数据。

Writes use a temporary file followed by an atomic replacement to reduce the risk
of corrupting existing records. / 写入时先生成临时文件，再以原子替换方式更新，
降低既有记录损坏风险。

## Tests / 测试

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug -DATTENDANCE_ENABLE_SANITIZERS=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

## Contributing, security, and license / 贡献、安全与许可

- [Contributing guide / 贡献指南](CONTRIBUTING.md)
- [Security policy / 安全策略](SECURITY.md)
- [MIT License](LICENSE)

[Documentation source / 文档统一来源](docs/DOCUMENTATION_SOURCE.md)
