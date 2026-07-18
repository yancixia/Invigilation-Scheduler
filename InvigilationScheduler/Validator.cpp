#include "Validator.h"

#include "Scheduler.h"

#include <QSet>

namespace
{
QString examName(const ExamRecord& exam)
{
    if (!exam.course.trimmed().isEmpty()) {
        return exam.course.trimmed();
    }
    return "未命名课程";
}
}

QStringList validateSchedule(const QVector<ExamRecord>& exams,
                             const QVector<Teacher>& teachers)
{
    QStringList messages;
    QSet<QString> teacherSet;
    for (const Teacher& teacher : teachers) {
        if (!teacher.name.trimmed().isEmpty()) {
            teacherSet.insert(teacher.name.trimmed());
        }
    }

    for (int i = 0; i < exams.size(); ++i) {
        const ExamRecord& exam = exams.at(i);
        const QString name = examName(exam);

        if (!exam.examTime.valid) {
            messages.append(QString("错误：课程“%1”的考试时间格式不正确：%2").arg(name, exam.examTime.error));
        }

        QSet<QString> seenInOneExam;
        int actualCount = 0;
        for (const QString& rawInvigilator : exam.invigilators) {
            const QString invigilator = rawInvigilator.trimmed();
            if (invigilator.isEmpty()) {
                continue;
            }
            ++actualCount;
            if (seenInOneExam.contains(invigilator)) {
                messages.append(QString("错误：课程“%1”中重复安排了监考教师“%2”。").arg(name, invigilator));
            }
            seenInOneExam.insert(invigilator);

            if (!teacherSet.contains(invigilator)) {
                messages.append(QString("错误：课程“%1”的监考教师“%2”不在教师名单中。").arg(name, invigilator));
            }
        }

        const int requiredCount = requiredInvigilatorCount(exam.studentCount);
        if (actualCount < requiredCount) {
            messages.append(QString("错误：课程“%1”需要 %2 名监考教师，当前只有 %3 名。")
                .arg(name)
                .arg(requiredCount)
                .arg(actualCount));
        }

        Q_UNUSED(i);
    }

    for (int i = 0; i < exams.size(); ++i) {
        for (int j = i + 1; j < exams.size(); ++j) {
            const ExamRecord& a = exams.at(i);
            const ExamRecord& b = exams.at(j);
            if (!hasTimeConflict(a.examTime, b.examTime)) {
                continue;
            }
            for (const QString& invigilator : a.invigilators) {
                if (!invigilator.trimmed().isEmpty() && b.invigilators.contains(invigilator)) {
                    messages.append(QString("错误：%1 在 %2 %3-%4 同时出现在“%5”和“%6”两场考试中。")
                        .arg(invigilator,
                             a.examTime.date,
                             a.examTime.startTime.toString("HH:mm"),
                             a.examTime.endTime.toString("HH:mm"),
                             examName(a),
                             examName(b)));
                }
            }
        }
    }

    return messages;
}
