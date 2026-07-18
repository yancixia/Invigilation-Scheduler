#ifndef SCHEDULER_H
#define SCHEDULER_H

#include "ExamRecord.h"
#include "Teacher.h"

#include <QStringList>
#include <QVector>

int requiredInvigilatorCount(int studentCount);
void scheduleInvigilators(QVector<ExamRecord>& exams,
                          QVector<Teacher>& teachers,
                          QStringList& warnings);

#endif
