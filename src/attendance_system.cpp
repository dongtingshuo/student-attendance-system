#include "attendance_system.h"

#include <algorithm>
#include <cerrno>
#include <cstdio>
#include <fstream>
#include <limits>
#include <sstream>

namespace
{
const std::size_t kNoIndex = std::numeric_limits<std::size_t>::max();

std::string lowercase_ascii(std::string value)
{
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char character) {
        if (character >= 'A' && character <= 'Z')
        {
            return static_cast<char>(character - 'A' + 'a');
        }
        return static_cast<char>(character);
    });
    return value;
}

std::vector<std::string> split_nonempty_tabs(const std::string &line)
{
    std::vector<std::string> fields;
    std::stringstream stream(line);
    std::string field;
    while (std::getline(stream, field, '\t'))
    {
        if (!field.empty())
        {
            fields.push_back(field);
        }
    }
    return fields;
}

bool parse_positive_int(const std::string &text, int *value)
{
    std::istringstream stream(text);
    int parsed = 0;
    char trailing = '\0';
    if (!(stream >> parsed) || (stream >> trailing) || parsed <= 0)
    {
        return false;
    }
    *value = parsed;
    return true;
}

std::string date_text(const AttendanceRecord &record)
{
    return std::to_string(record.month) + "-" + std::to_string(record.day);
}
} // namespace

bool AttendanceSystem::load(const std::string &path, std::string *error)
{
    std::ifstream input(path.c_str());
    if (!input)
    {
        if (errno == ENOENT)
        {
            records_.clear();
            return true;
        }
        if (error != nullptr)
        {
            *error = "Unable to open data file: " + path;
        }
        return false;
    }

    std::vector<AttendanceRecord> loaded;
    std::string line;
    std::size_t line_number = 0;
    while (std::getline(input, line))
    {
        ++line_number;
        if (!line.empty() && line.back() == '\r')
        {
            line.pop_back();
        }
        if (line.empty() || (line_number == 1 && line.find("学号") != std::string::npos))
        {
            continue;
        }

        const std::vector<std::string> fields = split_nonempty_tabs(line);
        if (fields.size() != 6U)
        {
            if (error != nullptr)
            {
                *error = "Invalid tab-separated record at line " + std::to_string(line_number);
            }
            return false;
        }

        AttendanceRecord record;
        record.student_id = fields[0];
        record.name = fields[1];
        record.status = fields[5];
        if (!parse_positive_int(fields[2], &record.class_number) ||
            !parse_positive_int(fields[3], &record.month) ||
            !parse_positive_int(fields[4], &record.day))
        {
            if (error != nullptr)
            {
                *error = "Invalid numeric field at line " + std::to_string(line_number);
            }
            return false;
        }
        std::string validation_error;
        if (!validate(record, &validation_error))
        {
            if (error != nullptr)
            {
                *error = "Invalid record at line " + std::to_string(line_number) + ": " +
                         validation_error;
            }
            return false;
        }
        const bool duplicate = std::any_of(
            loaded.begin(), loaded.end(), [&record](const AttendanceRecord &candidate) {
                return candidate.student_id == record.student_id &&
                       candidate.month == record.month && candidate.day == record.day;
            });
        if (duplicate)
        {
            if (error != nullptr)
            {
                *error = "Duplicate student/date record at line " + std::to_string(line_number);
            }
            return false;
        }
        loaded.push_back(record);
    }

    if (!input.eof())
    {
        if (error != nullptr)
        {
            *error = "Failed while reading data file: " + path;
        }
        return false;
    }

    records_.swap(loaded);
    return true;
}

bool AttendanceSystem::save(const std::string &path, std::string *error) const
{
    const std::string temporary_path = path + ".tmp";
    std::ofstream output(temporary_path.c_str(), std::ios::out | std::ios::trunc);
    if (!output)
    {
        if (error != nullptr)
        {
            *error = "Unable to create temporary data file: " + temporary_path;
        }
        return false;
    }

    output << "学号\t姓名\t班级\t考勤月\t考勤日\t考勤状态\n";
    for (const AttendanceRecord &record : records_)
    {
        output << record.student_id << '\t' << record.name << '\t' << record.class_number << '\t'
               << record.month << '\t' << record.day << '\t' << record.status << '\n';
    }
    output.close();
    if (!output)
    {
        std::remove(temporary_path.c_str());
        if (error != nullptr)
        {
            *error = "Failed while writing data file: " + temporary_path;
        }
        return false;
    }

    if (std::rename(temporary_path.c_str(), path.c_str()) != 0)
    {
        std::remove(temporary_path.c_str());
        if (error != nullptr)
        {
            *error = "Unable to replace data file: " + path;
        }
        return false;
    }
    return true;
}

bool AttendanceSystem::add(const AttendanceRecord &record, std::string *error)
{
    if (!validate(record, error))
    {
        return false;
    }
    if (has_duplicate_key(record, kNoIndex))
    {
        if (error != nullptr)
        {
            *error = "A record for this student and date already exists.";
        }
        return false;
    }
    records_.push_back(record);
    return true;
}

bool AttendanceSystem::update(std::size_t index,
                              const AttendanceRecord &record,
                              std::string *error)
{
    if (index >= records_.size())
    {
        if (error != nullptr)
        {
            *error = "Record index is out of range.";
        }
        return false;
    }
    if (!validate(record, error))
    {
        return false;
    }
    if (has_duplicate_key(record, index))
    {
        if (error != nullptr)
        {
            *error = "A record for this student and date already exists.";
        }
        return false;
    }
    records_[index] = record;
    return true;
}

bool AttendanceSystem::remove(std::size_t index, std::string *error)
{
    if (index >= records_.size())
    {
        if (error != nullptr)
        {
            *error = "Record index is out of range.";
        }
        return false;
    }
    records_.erase(records_.begin() + static_cast<std::ptrdiff_t>(index));
    return true;
}

std::vector<std::size_t> AttendanceSystem::search(const std::string &query) const
{
    const std::string normalized_query = lowercase_ascii(query);
    std::vector<std::size_t> matches;
    for (std::size_t index = 0; index < records_.size(); ++index)
    {
        const AttendanceRecord &record = records_[index];
        const bool match =
            lowercase_ascii(record.student_id).find(normalized_query) != std::string::npos ||
            lowercase_ascii(record.name).find(normalized_query) != std::string::npos ||
            std::to_string(record.class_number) == query ||
            date_text(record) == query || record.status == query;
        if (match)
        {
            matches.push_back(index);
        }
    }
    return matches;
}

bool AttendanceSystem::sort_by(const std::string &field, std::string *error)
{
    if (field == "id")
    {
        std::stable_sort(records_.begin(), records_.end(),
                         [](const AttendanceRecord &left, const AttendanceRecord &right) {
                             return left.student_id < right.student_id;
                         });
    }
    else if (field == "name")
    {
        std::stable_sort(records_.begin(), records_.end(),
                         [](const AttendanceRecord &left, const AttendanceRecord &right) {
                             return left.name < right.name;
                         });
    }
    else if (field == "class")
    {
        std::stable_sort(records_.begin(), records_.end(),
                         [](const AttendanceRecord &left, const AttendanceRecord &right) {
                             return left.class_number < right.class_number;
                         });
    }
    else if (field == "date")
    {
        std::stable_sort(records_.begin(), records_.end(),
                         [](const AttendanceRecord &left, const AttendanceRecord &right) {
                             return left.month != right.month ? left.month < right.month
                                                             : left.day < right.day;
                         });
    }
    else if (field == "status")
    {
        std::stable_sort(records_.begin(), records_.end(),
                         [](const AttendanceRecord &left, const AttendanceRecord &right) {
                             return left.status < right.status;
                         });
    }
    else
    {
        if (error != nullptr)
        {
            *error = "Unknown sort field. Use id, name, class, date, or status.";
        }
        return false;
    }
    return true;
}

std::map<std::string, std::size_t> AttendanceSystem::statistics() const
{
    std::map<std::string, std::size_t> result;
    for (const std::string &status : supported_statuses())
    {
        result[status] = 0U;
    }
    for (const AttendanceRecord &record : records_)
    {
        ++result[record.status];
    }
    return result;
}

const std::vector<AttendanceRecord> &AttendanceSystem::records() const
{
    return records_;
}

bool AttendanceSystem::validate(const AttendanceRecord &record, std::string *error)
{
    if (record.student_id.empty() || record.student_id.find('\t') != std::string::npos ||
        record.student_id.find('\n') != std::string::npos)
    {
        if (error != nullptr)
        {
            *error = "Student ID must be non-empty and cannot contain tabs or newlines.";
        }
        return false;
    }
    if (record.name.empty() || record.name.find('\t') != std::string::npos ||
        record.name.find('\n') != std::string::npos)
    {
        if (error != nullptr)
        {
            *error = "Name must be non-empty and cannot contain tabs or newlines.";
        }
        return false;
    }
    if (record.class_number <= 0)
    {
        if (error != nullptr)
        {
            *error = "Class number must be positive.";
        }
        return false;
    }
    static const int days_in_month[] = {0, 31, 29, 31, 30, 31, 30,
                                        31, 31, 30, 31, 30, 31};
    if (record.month < 1 || record.month > 12 || record.day < 1 ||
        record.day > days_in_month[record.month])
    {
        if (error != nullptr)
        {
            *error = "Month/day is outside the supported calendar range.";
        }
        return false;
    }
    const std::vector<std::string> &statuses = supported_statuses();
    if (std::find(statuses.begin(), statuses.end(), record.status) == statuses.end())
    {
        if (error != nullptr)
        {
            *error = "Unsupported attendance status.";
        }
        return false;
    }
    return true;
}

const std::vector<std::string> &AttendanceSystem::supported_statuses()
{
    static const std::vector<std::string> statuses = {"√", "X", "△", "○", "+", "-"};
    return statuses;
}

bool AttendanceSystem::has_duplicate_key(const AttendanceRecord &record,
                                         std::size_t ignored_index) const
{
    for (std::size_t index = 0; index < records_.size(); ++index)
    {
        if (index != ignored_index && records_[index].student_id == record.student_id &&
            records_[index].month == record.month && records_[index].day == record.day)
        {
            return true;
        }
    }
    return false;
}
