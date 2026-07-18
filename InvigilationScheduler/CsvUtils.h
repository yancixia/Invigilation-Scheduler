#ifndef CSVUTILS_H
#define CSVUTILS_H

#include <QString>
#include <QStringList>
#include <QVector>

namespace CsvUtils
{
QVector<QStringList> readCsv(const QString& filePath, QString* errorMessage = nullptr);
bool writeCsv(const QString& filePath, const QVector<QStringList>& rows, QString* errorMessage = nullptr);
QString escapeField(const QString& field);
}

#endif
