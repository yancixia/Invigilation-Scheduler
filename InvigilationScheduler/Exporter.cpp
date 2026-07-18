#include "Exporter.h"

#include "CsvUtils.h"

namespace
{
QString invigilatorAt(const ExamRecord& record, int index)
{
    return record.invigilatorAt(index);
}

QString teacherIdentity(const ExamRecord& record, const QString& teacherName)
{
    if (record.instructorNames.contains(teacherName)) {
        return "任课教师监考";
    }
    return "非任课教师监考";
}
}

namespace Exporter
{
bool exportExamSchedule(const QString& filePath,
                        const QVector<ExamRecord>& exams,
                        QString* errorMessage)
{
    QVector<QStringList> rows;
    rows.append({"开课学院", "课程", "教学班名称", "班级组成", "任课教师", "考试时间",
                 "考试教室", "考场人数", "监考学院", "监考教师1", "监考教师2", "监考教师3"});
    for (const ExamRecord& exam : exams) {
        rows.append({exam.openCollege,
                     exam.course,
                     exam.teachingClassName,
                     exam.classComposition,
                     exam.rawTeacherField,
                     exam.rawExamTime,
                     exam.examRoom,
                     QString::number(exam.studentCount),
                     exam.invigilatingCollege,
                     invigilatorAt(exam, 0),
                     invigilatorAt(exam, 1),
                     invigilatorAt(exam, 2)});
    }
    return CsvUtils::writeCsv(filePath, rows, errorMessage);
}

bool exportTeacherQuery(const QString& filePath,
                        const QVector<ExamRecord>& exams,
                        const QString& teacherName,
                        QString* errorMessage)
{
    QVector<QStringList> rows;
    rows.append({"课程", "任课教师", "考试时间", "考试教室", "考场人数", "该教师身份"});
    for (const ExamRecord& exam : exams) {
        rows.append({exam.course,
                     exam.rawTeacherField,
                     exam.rawExamTime,
                     exam.examRoom,
                     QString::number(exam.studentCount),
                     teacherIdentity(exam, teacherName)});
    }
    return CsvUtils::writeCsv(filePath, rows, errorMessage);
}

bool exportDateQuery(const QString& filePath,
                     const QVector<ExamRecord>& exams,
                     QString* errorMessage)
{
    QVector<QStringList> rows;
    rows.append({"课程", "任课教师", "考试时间", "考试教室", "考场人数",
                 "监考教师1", "监考教师2", "监考教师3"});
    for (const ExamRecord& exam : exams) {
        rows.append({exam.course,
                     exam.rawTeacherField,
                     exam.rawExamTime,
                     exam.examRoom,
                     QString::number(exam.studentCount),
                     invigilatorAt(exam, 0),
                     invigilatorAt(exam, 1),
                     invigilatorAt(exam, 2)});
    }
    return CsvUtils::writeCsv(filePath, rows, errorMessage);
}

bool exportStatistics(const QString& filePath,
                      const QVector<StatisticItem>& statistics,
                      QString* errorMessage)
{
    QVector<QStringList> rows;
    rows.append({"姓名", "总监考次数", "除了任课外的监考次数", "监考明细（课程/时间/地点）"});
    for (const StatisticItem& item : statistics) {
        rows.append({item.teacherName,
                     QString::number(item.totalInvigilationCount),
                     QString::number(item.nonInstructorInvigilationCount),
                     item.invigilationDetails.join("\n")});
    }
    return CsvUtils::writeCsv(filePath, rows, errorMessage);
}

QVector<ExamRecord> queryByTeacher(const QVector<ExamRecord>& exams, const QString& teacherName)
{
    QVector<ExamRecord> result;
    const QString name = teacherName.trimmed();
    for (const ExamRecord& exam : exams) {
        if (exam.invigilators.contains(name)) {
            result.append(exam);
        }
    }
    return result;
}

QVector<ExamRecord> queryByDate(const QVector<ExamRecord>& exams, const QString& date)
{
    QVector<ExamRecord> result;
    const QString targetDate = date.trimmed();
    for (const ExamRecord& exam : exams) {
        if (exam.examTime.valid && exam.examTime.date == targetDate) {
            result.append(exam);
        }
    }
    return result;
}
}
