#ifndef EXPORTER_H
#define EXPORTER_H

#include "ExamRecord.h"
#include "Statistics.h"

#include <QString>
#include <QVector>

namespace Exporter
{
bool exportExamSchedule(const QString& filePath,
                        const QVector<ExamRecord>& exams,
                        QString* errorMessage = nullptr);
bool exportTeacherQuery(const QString& filePath,
                        const QVector<ExamRecord>& exams,
                        const QString& teacherName,
                        QString* errorMessage = nullptr);
bool exportDateQuery(const QString& filePath,
                     const QVector<ExamRecord>& exams,
                     QString* errorMessage = nullptr);
bool exportStatistics(const QString& filePath,
                      const QVector<StatisticItem>& statistics,
                      QString* errorMessage = nullptr);

QVector<ExamRecord> queryByTeacher(const QVector<ExamRecord>& exams, const QString& teacherName);
QVector<ExamRecord> queryByDate(const QVector<ExamRecord>& exams, const QString& date);
}

#endif
