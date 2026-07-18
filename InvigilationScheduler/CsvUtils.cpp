#include "CsvUtils.h"

#include <QFile>
#include <QTextStream>
#include <QtGlobal>

#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
#include <QStringConverter>
#endif

namespace
{
void setUtf8(QTextStream& stream)
{
#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
    stream.setCodec("UTF-8");
#else
    stream.setEncoding(QStringConverter::Utf8);
#endif
}

bool rowHasData(const QStringList& row)
{
    for (const QString& field : row) {
        if (!field.trimmed().isEmpty()) {
            return true;
        }
    }
    return false;
}
}

namespace CsvUtils
{
QVector<QStringList> readCsv(const QString& filePath, QString* errorMessage)
{
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        if (errorMessage) {
            *errorMessage = QString("无法打开文件：%1").arg(filePath);
        }
        return {};
    }

    QTextStream stream(&file);
    setUtf8(stream);
    QString content = stream.readAll();
    if (!content.isEmpty() && content.at(0).unicode() == 0xFEFF) {
        content.remove(0, 1);
    }

    QVector<QStringList> rows;
    QStringList row;
    QString field;
    bool inQuotes = false;

    for (int i = 0; i < content.size(); ++i) {
        const QChar ch = content.at(i);
        if (ch == '"') {
            if (inQuotes && i + 1 < content.size() && content.at(i + 1) == '"') {
                field.append('"');
                ++i;
            } else {
                inQuotes = !inQuotes;
            }
        } else if (ch == ',' && !inQuotes) {
            row.append(field);
            field.clear();
        } else if ((ch == '\n' || ch == '\r') && !inQuotes) {
            row.append(field);
            field.clear();
            if (rowHasData(row)) {
                rows.append(row);
            }
            row.clear();
            if (ch == '\r' && i + 1 < content.size() && content.at(i + 1) == '\n') {
                ++i;
            }
        } else {
            field.append(ch);
        }
    }

    if (!field.isEmpty() || !row.isEmpty()) {
        row.append(field);
        if (rowHasData(row)) {
            rows.append(row);
        }
    }

    if (inQuotes && errorMessage) {
        *errorMessage = "CSV 文件中有未闭合的双引号，请检查文件格式。";
    }
    return rows;
}

QString escapeField(const QString& field)
{
    QString result = field;
    const bool needQuotes = result.contains(',') || result.contains('"') ||
        result.contains('\n') || result.contains('\r');
    result.replace("\"", "\"\"");
    if (needQuotes) {
        result = "\"" + result + "\"";
    }
    return result;
}

bool writeCsv(const QString& filePath, const QVector<QStringList>& rows, QString* errorMessage)
{
    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
        if (errorMessage) {
            *errorMessage = QString("无法写入文件：%1").arg(filePath);
        }
        return false;
    }

    file.write("\xEF\xBB\xBF");
    QTextStream stream(&file);
    setUtf8(stream);

    for (const QStringList& row : rows) {
        QStringList escaped;
        for (const QString& field : row) {
            escaped.append(escapeField(field));
        }
        stream << escaped.join(",") << '\n';
    }
    return true;
}
}
