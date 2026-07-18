#include "DataLoader.h"

#include "CsvUtils.h"

#include <QMap>
#include <QRegularExpression>
#include <QSet>

namespace
{
QString cleanHeader(QString text)
{
    text = text.trimmed();
    if (!text.isEmpty() && text.at(0).unicode() == 0xFEFF) {
        text.remove(0, 1);
    }
    text.remove(QRegularExpression("\\s+"));
    return text;
}

bool looksLikeHeader(const QStringList& row)
{
    for (const QString& cell : row) {
        const QString header = cleanHeader(cell);
        if (header.contains("课程") || header.contains("任课教师") || header.contains("考试时间")) {
            return true;
        }
    }
    return false;
}

int findColumn(const QStringList& headers, const QStringList& names)
{
    for (const QString& expected : names) {
        const QString target = cleanHeader(expected);
        for (int i = 0; i < headers.size(); ++i) {
            if (cleanHeader(headers.at(i)) == target) {
                return i;
            }
        }
    }
    for (const QString& expected : names) {
        const QString target = cleanHeader(expected);
        for (int i = 0; i < headers.size(); ++i) {
            if (cleanHeader(headers.at(i)).contains(target)) {
                return i;
            }
        }
    }
    return -1;
}

QString valueAt(const QStringList& row, int index)
{
    if (index >= 0 && index < row.size()) {
        return row.at(index).trimmed();
    }
    return QString();
}

QString valueByHeaders(const QStringList& row,
                       const QStringList& headers,
                       const QStringList& names,
                       int defaultIndex)
{
    const int headerIndex = findColumn(headers, names);
    if (headerIndex >= 0) {
        return valueAt(row, headerIndex);
    }
    return valueAt(row, defaultIndex);
}

bool rowIsEmpty(const QStringList& row)
{
    for (const QString& field : row) {
        if (!field.trimmed().isEmpty()) {
            return false;
        }
    }
    return true;
}

bool isClearlyOtherCollege(const QString& college)
{
    const QString normalized = cleanHeader(college);
    if (normalized.isEmpty()) {
        return false;
    }
    return !normalized.contains("计算机");
}

void readInvigilatorsIfPresent(ExamRecord& record, const QStringList& row, const QStringList& headers)
{
    const int inv1 = findColumn(headers, {"监考教师1", "监考教师一"});
    const int inv2 = findColumn(headers, {"监考教师2", "监考教师二"});
    const int inv3 = findColumn(headers, {"监考教师3", "监考教师三"});
    const QVector<int> columns{inv1, inv2, inv3};
    for (int column : columns) {
        const QString name = valueAt(row, column);
        if (!name.isEmpty()) {
            record.invigilators.append(name);
        }
    }
}
}

namespace DataLoader
{
QVector<Teacher> loadTeachers(const QString& filePath, QString* errorMessage)
{
    QString csvError;
    QVector<QStringList> rows = CsvUtils::readCsv(filePath, &csvError);
    if (!csvError.isEmpty() && rows.isEmpty()) {
        if (errorMessage) {
            *errorMessage = csvError;
        }
        return {};
    }

    QVector<Teacher> teachers;
    QSet<QString> seen;
    for (int i = 0; i < rows.size(); ++i) {
        if (rows.at(i).isEmpty()) {
            continue;
        }
        QString name = rows.at(i).at(0).trimmed();
        if (i == 0 && (name == "姓名" || name == "教师姓名" || name == "老师姓名")) {
            continue;
        }
        if (!name.isEmpty() && !seen.contains(name)) {
            teachers.append(Teacher(name));
            seen.insert(name);
        }
    }

    if (teachers.isEmpty() && errorMessage) {
        *errorMessage = "教师名单为空，请确认 CSV 中每行至少有一个教师姓名。";
    }
    return teachers;
}

QVector<ExamRecord> loadExamRecords(const QString& filePath,
                                    QStringList* warnings,
                                    QString* errorMessage)
{
    QString csvError;
    QVector<QStringList> rows = CsvUtils::readCsv(filePath, &csvError);
    if (!csvError.isEmpty() && rows.isEmpty()) {
        if (errorMessage) {
            *errorMessage = csvError;
        }
        return {};
    }
    if (rows.isEmpty()) {
        if (errorMessage) {
            *errorMessage = "考试安排 CSV 为空。";
        }
        return {};
    }

    QStringList headers;
    int startRow = 0;
    if (looksLikeHeader(rows.first())) {
        headers = rows.first();
        startRow = 1;
    } else {
        headers = {"开课学院", "课程", "教学班名称", "班级组成", "任课教师",
                   "考试时间", "考试教室", "考场人数", "监考学院"};
    }

    QVector<ExamRecord> exams;
    for (int r = startRow; r < rows.size(); ++r) {
        const QStringList row = rows.at(r);
        if (rowIsEmpty(row)) {
            continue;
        }

        ExamRecord record;
        record.openCollege = valueByHeaders(row, headers, {"开课学院"}, 0);
        record.course = valueByHeaders(row, headers, {"课程", "课程名称"}, 1);
        record.teachingClassName = valueByHeaders(row, headers, {"教学班名称", "教学班"}, 2);
        record.classComposition = valueByHeaders(row, headers, {"班级组成"}, 3);
        record.rawTeacherField = valueByHeaders(row, headers, {"任课教师", "授课教师"}, 4);
        record.instructorNames = parseTeacherNames(record.rawTeacherField);
        record.rawExamTime = valueByHeaders(row, headers, {"考试时间"}, 5);
        record.examTime = parseExamTime(record.rawExamTime);
        record.examRoom = valueByHeaders(row, headers, {"考试教室", "教室"}, 6);

        bool ok = false;
        const QString countText = valueByHeaders(row, headers, {"考场人数", "考试人数", "人数"}, 7);
        record.studentCount = countText.toInt(&ok);
        if (!ok || record.studentCount < 0) {
            record.studentCount = 0;
            if (warnings) {
                warnings->append(QString("第 %1 行的考场人数不是有效数字，已暂按 0 处理，请后续修改。").arg(r + 1));
            }
        }

        record.invigilatingCollege = valueByHeaders(row, headers, {"监考学院"}, 8);
        readInvigilatorsIfPresent(record, row, headers);

        if (!record.examTime.valid && warnings) {
            warnings->append(QString("第 %1 行考试时间格式有问题：%2").arg(r + 1).arg(record.examTime.error));
        }

        exams.append(record);
    }

    if (exams.isEmpty() && errorMessage) {
        *errorMessage = "没有读取到有效的考试记录。";
    }
    return exams;
}

QVector<ExamRecord> filterDepartmentExams(const QVector<ExamRecord>& exams,
                                          const QVector<Teacher>& teachers)
{
    QVector<ExamRecord> result;
    for (const ExamRecord& exam : exams) {
        bool belongsToDepartment = false;
        for (const Teacher& teacher : teachers) {
            if (teacher.name.isEmpty()) {
                continue;
            }
            if (exam.rawTeacherField.contains(teacher.name) ||
                exam.instructorNames.contains(teacher.name)) {
                belongsToDepartment = !isClearlyOtherCollege(exam.openCollege);
                break;
            }
        }
        if (belongsToDepartment) {
            result.append(exam);
        }
    }
    return result;
}
}
