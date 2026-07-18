#include "ExamRecord.h"

#include <QRegularExpression>
#include <QSet>

QString ExamRecord::invigilatorAt(int index) const
{
    if (index >= 0 && index < invigilators.size()) {
        return invigilators.at(index);
    }
    return QString();
}

bool ExamRecord::hasInstructor(const QString& teacherName) const
{
    return instructorNames.contains(teacherName.trimmed());
}

static void appendUniqueName(QStringList& names, const QString& rawName)
{
    QString name = rawName.trimmed();
    name.remove(QRegularExpression(R"(^[0-9A-Za-z_-]+\s*/\s*)"));
    name = name.trimmed();
    if (!name.isEmpty() && !names.contains(name)) {
        names.append(name);
    }
}

QStringList parseTeacherNames(const QString& rawTeacherField)
{
    QString text = rawTeacherField.trimmed();
    QStringList names;
    if (text.isEmpty()) {
        return names;
    }

    QRegularExpression withNumberPattern(
        R"((?:^|[\s,，;；、]+)[0-9A-Za-z_-]+\s*/\s*([^0-9,，;；、\s/]+))");
    QRegularExpressionMatchIterator it = withNumberPattern.globalMatch(text);
    while (it.hasNext()) {
        appendUniqueName(names, it.next().captured(1));
    }

    if (!names.isEmpty()) {
        return names;
    }

    QString normalized = text;
    normalized.replace(QRegularExpression("[,，;；、\\t\\r\\n]+"), " ");
    const QStringList pieces = normalized.split(QRegularExpression("\\s+"), Qt::SkipEmptyParts);
    for (const QString& piece : pieces) {
        if (piece.contains('/')) {
            appendUniqueName(names, piece.section('/', -1));
        } else {
            appendUniqueName(names, piece);
        }
    }
    return names;
}
