#include "ExamTime.h"

#include <QRegularExpression>

QString ExamTime::toDisplayString() const
{
    if (valid) {
        return QString("%1(%2-%3)")
            .arg(date, startTime.toString("HH:mm"), endTime.toString("HH:mm"));
    }
    return rawText;
}

static QDate parseDateText(const QString& text)
{
    QDate date = QDate::fromString(text, "yyyy-MM-dd");
    if (!date.isValid()) {
        date = QDate::fromString(text, "yyyy-M-d");
    }
    return date;
}

static QTime parseTimeText(const QString& text)
{
    QTime time = QTime::fromString(text, "HH:mm");
    if (!time.isValid()) {
        time = QTime::fromString(text, "H:mm");
    }
    return time;
}

ExamTime parseExamTime(const QString& rawTime)
{
    ExamTime result;
    result.rawText = rawTime.trimmed();

    QRegularExpression pattern(
        R"(^\s*(\d{4}-\d{1,2}-\d{1,2})\s*[\(（]\s*(\d{1,2}:\d{2})\s*[-~—－]\s*(\d{1,2}:\d{2})\s*[\)）]\s*$)");
    QRegularExpressionMatch match = pattern.match(result.rawText);
    if (!match.hasMatch()) {
        result.error = "考试时间格式应为 YYYY-MM-DD(HH:mm-HH:mm)，例如 2024-06-20(16:00-18:00)。";
        return result;
    }

    QDate date = parseDateText(match.captured(1));
    QTime start = parseTimeText(match.captured(2));
    QTime end = parseTimeText(match.captured(3));

    if (!date.isValid()) {
        result.error = "考试日期无效，请检查年月日。";
        return result;
    }
    if (!start.isValid() || !end.isValid()) {
        result.error = "考试开始时间或结束时间无效。";
        return result;
    }
    if (start >= end) {
        result.error = "考试结束时间必须晚于开始时间。";
        return result;
    }

    result.date = date.toString("yyyy-MM-dd");
    result.startTime = start;
    result.endTime = end;
    result.valid = true;
    return result;
}

bool hasTimeConflict(const ExamTime& a, const ExamTime& b)
{
    if (!a.valid || !b.valid) {
        return false;
    }
    if (a.date != b.date) {
        return false;
    }
    return a.startTime < b.endTime && b.startTime < a.endTime;
}
