#ifndef STATISTICS_H
#define STATISTICS_H

#include "ExamRecord.h"
#include "Teacher.h"

#include <QString>
#include <QStringList>
#include <QVector>

struct StatisticItem
{
    QString teacherName;
    int totalInvigilationCount = 0;
    int nonInstructorInvigilationCount = 0;
    QStringList invigilationDetails;
};

QVector<StatisticItem> generateStatistics(const QVector<ExamRecord>& exams,
                                          const QVector<Teacher>& teachers);

#endif
