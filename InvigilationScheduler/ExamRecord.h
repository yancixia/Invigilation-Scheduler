#ifndef EXAMRECORD_H
#define EXAMRECORD_H

#include "ExamTime.h"

#include <QString>
#include <QStringList>

struct ExamRecord
{
    QString openCollege;
    QString course;
    QString teachingClassName;
    QString classComposition;
    QString rawTeacherField;
    QStringList instructorNames;
    QString rawExamTime;
    ExamTime examTime;
    QString examRoom;
    int studentCount = 0;
    QString invigilatingCollege;
    QStringList invigilators;

    QString invigilatorAt(int index) const;
    bool hasInstructor(const QString& teacherName) const;
};

QStringList parseTeacherNames(const QString& rawTeacherField);

#endif
