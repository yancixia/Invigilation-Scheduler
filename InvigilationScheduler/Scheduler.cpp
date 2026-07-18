#include "Scheduler.h"

#include <algorithm>

int requiredInvigilatorCount(int studentCount)
{
    return studentCount > 50 ? 3 : 2;
}

namespace
{
bool teacherNameLess(const Teacher& a, const Teacher& b)
{
    return QString::localeAwareCompare(a.name, b.name) < 0;
}

int findTeacherIndex(const QVector<Teacher>& teachers, const QString& name)
{
    for (int i = 0; i < teachers.size(); ++i) {
        if (teachers.at(i).name == name) {
            return i;
        }
    }
    return -1;
}

bool canAssign(const ExamRecord& exam, const Teacher& teacher)
{
    return !exam.invigilators.contains(teacher.name) && teacher.isAvailable(exam.examTime);
}

void assignTeacher(ExamRecord& exam, Teacher& teacher)
{
    exam.invigilators.append(teacher.name);
    teacher.assign(exam.examTime);
}
}

void scheduleInvigilators(QVector<ExamRecord>& exams,
                          QVector<Teacher>& teachers,
                          QStringList& warnings)
{
    for (Teacher& teacher : teachers) {
        teacher.reset();
    }
    std::sort(teachers.begin(), teachers.end(), teacherNameLess);

    std::sort(exams.begin(), exams.end(), [](const ExamRecord& a, const ExamRecord& b) {
        if (a.examTime.valid != b.examTime.valid) {
            return a.examTime.valid;
        }
        if (a.examTime.date != b.examTime.date) {
            return a.examTime.date < b.examTime.date;
        }
        if (a.examTime.startTime != b.examTime.startTime) {
            return a.examTime.startTime < b.examTime.startTime;
        }
        return a.examRoom < b.examRoom;
    });

    for (ExamRecord& exam : exams) {
        exam.invigilators.clear();
        const int requiredCount = requiredInvigilatorCount(exam.studentCount);

        if (!exam.examTime.valid) {
            warnings.append(QString("课程“%1”的考试时间格式不正确，系统会继续处理，但请人工检查：%2")
                .arg(exam.course, exam.examTime.error));
        }

        for (const QString& instructor : exam.instructorNames) {
            if (exam.invigilators.size() >= requiredCount) {
                break;
            }
            const int teacherIndex = findTeacherIndex(teachers, instructor);
            if (teacherIndex < 0) {
                continue;
            }
            if (canAssign(exam, teachers[teacherIndex])) {
                assignTeacher(exam, teachers[teacherIndex]);
            }
        }

        while (exam.invigilators.size() < requiredCount) {
            QVector<int> candidates;
            for (int i = 0; i < teachers.size(); ++i) {
                if (canAssign(exam, teachers.at(i))) {
                    candidates.append(i);
                }
            }

            if (candidates.isEmpty()) {
                break;
            }

            std::sort(candidates.begin(), candidates.end(), [&](int left, int right) {
                if (teachers.at(left).invigilationCount != teachers.at(right).invigilationCount) {
                    return teachers.at(left).invigilationCount < teachers.at(right).invigilationCount;
                }
                return QString::localeAwareCompare(teachers.at(left).name, teachers.at(right).name) < 0;
            });

            assignTeacher(exam, teachers[candidates.first()]);
        }

        if (exam.invigilators.size() < requiredCount) {
            warnings.append(QString("课程“%1”需要 %2 名监考教师，但当前只能安排 %3 名，请人工补充或调整考试时间。")
                .arg(exam.course)
                .arg(requiredCount)
                .arg(exam.invigilators.size()));
        }
    }
}
