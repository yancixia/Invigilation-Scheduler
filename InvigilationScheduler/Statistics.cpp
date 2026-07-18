#include "Statistics.h"

#include <QMap>

namespace
{
QString buildInvigilationDetail(const ExamRecord& exam)
{
    return QString("%1 / %2 / %3")
        .arg(exam.course.trimmed(),
             exam.rawExamTime.trimmed(),
             exam.examRoom.trimmed());
}
}

QVector<StatisticItem> generateStatistics(const QVector<ExamRecord>& exams,
                                          const QVector<Teacher>& teachers)
{
    QMap<QString, StatisticItem> items;
    for (const Teacher& teacher : teachers) {
        if (!teacher.name.trimmed().isEmpty()) {
            StatisticItem item;
            item.teacherName = teacher.name.trimmed();
            items.insert(item.teacherName, item);
        }
    }

    int total = 0;
    int totalNonInstructor = 0;

    for (const ExamRecord& exam : exams) {
        for (const QString& rawName : exam.invigilators) {
            const QString name = rawName.trimmed();
            if (name.isEmpty()) {
                continue;
            }
            if (!items.contains(name)) {
                StatisticItem item;
                item.teacherName = name;
                items.insert(name, item);
            }
            items[name].totalInvigilationCount += 1;
            items[name].invigilationDetails.append(buildInvigilationDetail(exam));
            total += 1;
            if (!exam.instructorNames.contains(name)) {
                items[name].nonInstructorInvigilationCount += 1;
                totalNonInstructor += 1;
            }
        }
    }

    QVector<StatisticItem> result;
    for (auto it = items.cbegin(); it != items.cend(); ++it) {
        result.append(it.value());
    }

    StatisticItem summary;
    summary.teacherName = "合计";
    summary.totalInvigilationCount = total;
    summary.nonInstructorInvigilationCount = totalNonInstructor;
    summary.invigilationDetails.append(QString("本系教师一共监考 %1 次").arg(total));
    result.append(summary);
    return result;
}
