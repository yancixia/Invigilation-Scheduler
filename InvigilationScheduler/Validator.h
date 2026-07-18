#ifndef VALIDATOR_H
#define VALIDATOR_H

#include "ExamRecord.h"
#include "Teacher.h"

#include <QStringList>
#include <QVector>

QStringList validateSchedule(const QVector<ExamRecord>& exams,
                             const QVector<Teacher>& teachers);

#endif
