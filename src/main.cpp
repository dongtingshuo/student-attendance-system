#include "attendance_system.h"

#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>
#include <vector>

namespace
{
bool parse_int(const std::string &text, int *value)
{
    std::istringstream stream(text);
    int parsed = 0;
    char trailing = '\0';
    if (!(stream >> parsed) || (stream >> trailing))
    {
        return false;
    }
    *value = parsed;
    return true;
}

std::string prompt(const std::string &label)
{
    std::cout << label;
    std::string value;
    std::getline(std::cin, value);
    return value;
}

bool prompt_int(const std::string &label, int *value)
{
    return parse_int(prompt(label), value);
}

bool prompt_record(AttendanceRecord *record)
{
    record->student_id = prompt("Student ID / 学号: ");
    record->name = prompt("Name / 姓名: ");
    if (!prompt_int("Class number / 班级: ", &record->class_number) ||
        !prompt_int("Month (1-12) / 月: ", &record->month) ||
        !prompt_int("Day / 日: ", &record->day))
    {
        std::cerr << "Invalid numeric input. / 数字输入无效。\n";
        return false;
    }

    std::cout << "Status / 状态: 1=√ Present, 2=X Absent, 3=△ Personal leave, "
                 "4=○ Sick leave, 5=+ Late, 6=- Leave early\n";
    int status_choice = 0;
    if (!prompt_int("> ", &status_choice) || status_choice < 1 || status_choice > 6)
    {
        std::cerr << "Invalid status. / 状态无效。\n";
        return false;
    }
    record->status =
        AttendanceSystem::supported_statuses()[static_cast<std::size_t>(status_choice - 1)];
    return true;
}

void print_record(const AttendanceRecord &record, std::size_t index)
{
    std::cout << std::left << std::setw(5) << (index + 1U) << std::setw(16) << record.student_id
              << std::setw(18) << record.name << std::setw(8) << record.class_number
              << std::setw(10) << (std::to_string(record.month) + "-" +
                                    std::to_string(record.day))
              << record.status << '\n';
}

void print_records(const AttendanceSystem &system,
                   const std::vector<std::size_t> *selected = nullptr)
{
    std::cout << std::left << std::setw(5) << "No." << std::setw(16) << "Student ID"
              << std::setw(18) << "Name" << std::setw(8) << "Class" << std::setw(10) << "Date"
              << "Status\n";
    if (selected == nullptr)
    {
        for (std::size_t index = 0; index < system.records().size(); ++index)
        {
            print_record(system.records()[index], index);
        }
    }
    else
    {
        for (std::size_t index : *selected)
        {
            print_record(system.records()[index], index);
        }
    }
}

bool parse_one_based_index(const std::string &text, std::size_t count, std::size_t *index)
{
    int parsed = 0;
    if (!parse_int(text, &parsed) || parsed < 1 ||
        static_cast<std::size_t>(parsed) > count)
    {
        return false;
    }
    *index = static_cast<std::size_t>(parsed - 1);
    return true;
}

bool save_or_report(const AttendanceSystem &system, const std::string &path)
{
    std::string error;
    if (!system.save(path, &error))
    {
        std::cerr << "Save failed / 保存失败: " << error << '\n';
        return false;
    }
    return true;
}
} // namespace

int main(int argc, char **argv)
{
    const std::string data_path = argc > 1 ? argv[1] : "data/student_data.txt";
    AttendanceSystem system;
    std::string error;
    if (!system.load(data_path, &error))
    {
        std::cerr << "Load failed / 读取失败: " << error << '\n';
        return EXIT_FAILURE;
    }

    std::cout << "Student Attendance System / 大学生考勤系统\n"
              << "Loaded " << system.records().size() << " record(s) from " << data_path << ".\n";

    for (;;)
    {
        std::cout << "\n1 List  2 Add  3 Search  4 Update  5 Delete  6 Sort  "
                     "7 Statistics  8 Save & Quit\n"
                  << "1 列表  2 新增  3 查找  4 修改  5 删除  6 排序  7 统计  8 保存退出\n";
        int choice = 0;
        if (!prompt_int("> ", &choice))
        {
            if (std::cin.eof())
            {
                return save_or_report(system, data_path) ? EXIT_SUCCESS : EXIT_FAILURE;
            }
            std::cerr << "Please enter a number. / 请输入数字。\n";
            continue;
        }

        if (choice == 1)
        {
            print_records(system);
        }
        else if (choice == 2)
        {
            AttendanceRecord record;
            if (prompt_record(&record) && !system.add(record, &error))
            {
                std::cerr << "Add failed / 新增失败: " << error << '\n';
            }
        }
        else if (choice == 3)
        {
            const std::string query =
                prompt("Search ID, name, class, M-D, or status / 输入查询内容: ");
            const std::vector<std::size_t> matches = system.search(query);
            print_records(system, &matches);
            std::cout << matches.size() << " match(es). / 条匹配记录。\n";
        }
        else if (choice == 4 || choice == 5)
        {
            print_records(system);
            std::size_t index = 0;
            if (!parse_one_based_index(prompt("Record number / 记录序号: "),
                                       system.records().size(), &index))
            {
                std::cerr << "Invalid record number. / 记录序号无效。\n";
                continue;
            }
            if (choice == 4)
            {
                AttendanceRecord record;
                if (prompt_record(&record) && !system.update(index, record, &error))
                {
                    std::cerr << "Update failed / 修改失败: " << error << '\n';
                }
            }
            else if (!system.remove(index, &error))
            {
                std::cerr << "Delete failed / 删除失败: " << error << '\n';
            }
        }
        else if (choice == 6)
        {
            const std::string field =
                prompt("Sort field (id/name/class/date/status) / 排序字段: ");
            if (!system.sort_by(field, &error))
            {
                std::cerr << "Sort failed / 排序失败: " << error << '\n';
            }
        }
        else if (choice == 7)
        {
            const std::map<std::string, std::size_t> counts = system.statistics();
            for (const auto &entry : counts)
            {
                std::cout << entry.first << ": " << entry.second << '\n';
            }
        }
        else if (choice == 8)
        {
            return save_or_report(system, data_path) ? EXIT_SUCCESS : EXIT_FAILURE;
        }
        else
        {
            std::cerr << "Unknown option. / 未知选项。\n";
        }
    }
}
