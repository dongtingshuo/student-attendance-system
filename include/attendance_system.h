#ifndef ATTENDANCE_SYSTEM_H
#define ATTENDANCE_SYSTEM_H

#include <cstddef>
#include <map>
#include <string>
#include <vector>

struct AttendanceRecord
{
    std::string student_id;
    std::string name;
    int class_number = 0;
    int month = 0;
    int day = 0;
    std::string status;
};

class AttendanceSystem
{
public:
    bool load(const std::string &path, std::string *error);
    bool save(const std::string &path, std::string *error) const;

    bool add(const AttendanceRecord &record, std::string *error);
    bool update(std::size_t index, const AttendanceRecord &record, std::string *error);
    bool remove(std::size_t index, std::string *error);

    std::vector<std::size_t> search(const std::string &query) const;
    bool sort_by(const std::string &field, std::string *error);
    std::map<std::string, std::size_t> statistics() const;

    const std::vector<AttendanceRecord> &records() const;

    static bool validate(const AttendanceRecord &record, std::string *error);
    static const std::vector<std::string> &supported_statuses();

private:
    bool has_duplicate_key(const AttendanceRecord &record, std::size_t ignored_index) const;

    std::vector<AttendanceRecord> records_;
};

#endif
