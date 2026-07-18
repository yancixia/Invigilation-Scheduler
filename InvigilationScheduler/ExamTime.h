#ifndef EXAMTIME_H
#define EXAMTIME_H

#include <QDate>
#include <QString>
#include <QTime>

struct ExamTime
{
    QString rawText;
    QString date;
    QTime startTime;
    QTime endTime;
    bool valid = false;
    QString error;

    QString toDisplayString() const;
};

ExamTime parseExamTime(const QString& rawTime);
bool hasTimeConflict(const ExamTime& a, const ExamTime& b);

#endif
