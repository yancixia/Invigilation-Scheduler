#ifndef DATALOADER_H
#define DATALOADER_H

#include "ExamRecord.h"
#include "Teacher.h"

#include <QString>
#include <QStringList>
#include <QVector>

namespace DataLoader
{
QVector<Teacher> loadTeachers(const QString& filePath, QString* errorMessage = nullptr);
QVector<ExamRecord> loadExamRecords(const QString& filePath,
                                    QStringList* warnings = nullptr,
                                    QString* errorMessage = nullptr);
QVector<ExamRecord> filterDepartmentExams(const QVector<ExamRecord>& exams,
                                          const QVector<Teacher>& teachers);
}

#endif
