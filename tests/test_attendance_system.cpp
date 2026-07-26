#include "attendance_system.h"

#include <cassert>
#include <cstdio>
#include <map>
#include <string>

namespace
{
AttendanceRecord record(const std::string &id,
                        const std::string &name,
                        int class_number,
                        int month,
                        int day,
                        const std::string &status)
{
    AttendanceRecord value;
    value.student_id = id;
    value.name = name;
    value.class_number = class_number;
    value.month = month;
    value.day = day;
    value.status = status;
    return value;
}
} // namespace

int main()
{
    AttendanceSystem system;
    std::string error;

    assert(system.add(record("2026002", "Bob", 2, 3, 2, "X"), &error));
    assert(system.add(record("2026001", "Alice Zhang", 1, 3, 1, "√"), &error));
    assert(!system.add(record("2026001", "Duplicate", 1, 3, 1, "√"), &error));
    assert(!system.add(record("bad", "Date", 1, 2, 30, "√"), &error));
    assert(!system.add(record("bad", "Status", 1, 1, 1, "?"), &error));

    const std::vector<std::size_t> matches = system.search("alice");
    assert(matches.size() == 1U);
    assert(system.records()[matches[0]].student_id == "2026001");

    assert(system.sort_by("id", &error));
    assert(system.records()[0].student_id == "2026001");

    const std::map<std::string, std::size_t> counts = system.statistics();
    assert(counts.at("√") == 1U);
    assert(counts.at("X") == 1U);

    const AttendanceRecord updated = record("2026001", "Alice Zhang", 1, 3, 1, "+");
    assert(system.update(0U, updated, &error));
    assert(system.remove(1U, &error));
    assert(system.records().size() == 1U);

    const std::string path = "attendance_test_data.tsv";
    assert(system.save(path, &error));

    AttendanceSystem reloaded;
    assert(reloaded.load(path, &error));
    assert(reloaded.records().size() == 1U);
    assert(reloaded.records()[0].name == "Alice Zhang");
    assert(reloaded.records()[0].status == "+");
    assert(std::remove(path.c_str()) == 0);
    return 0;
}
