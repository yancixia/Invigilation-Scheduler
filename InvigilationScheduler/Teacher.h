#ifndef TEACHER_H
#define TEACHER_H

#include "ExamTime.h"

#include <QString>
#include <QVector>

struct Teacher
{
    QString name;
    int invigilationCount = 0;
    QVector<ExamTime> occupiedTimes;

    Teacher() = default;
    explicit Teacher(const QString& teacherName);

    bool isAvailable(const ExamTime& time) const;
    void assign(const ExamTime& time);
    void reset();
};

#endif
