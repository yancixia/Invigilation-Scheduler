#include "Teacher.h"

Teacher::Teacher(const QString& teacherName)
    : name(teacherName.trimmed())
{
}

bool Teacher::isAvailable(const ExamTime& time) const
{
    if (!time.valid) {
        return true;
    }
    for (const ExamTime& occupied : occupiedTimes) {
        if (hasTimeConflict(occupied, time)) {
            return false;
        }
    }
    return true;
}

void Teacher::assign(const ExamTime& time)
{
    ++invigilationCount;
    if (time.valid) {
        occupiedTimes.append(time);
    }
}

void Teacher::reset()
{
    invigilationCount = 0;
    occupiedTimes.clear();
}
