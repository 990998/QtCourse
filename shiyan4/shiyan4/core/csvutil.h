#ifndef CSVUTIL_H
#define CSVUTIL_H

#include <QList>
#include <QString>
#include <QStringList>

// 简单的 CSV 写入工具：UTF-8 + BOM，自动转义逗号、引号和换行。
namespace CsvUtil {

QString escapeField(const QString &value);

bool writeRows(const QString &filePath, const QStringList &header,
               const QList<QStringList> &rows, QString *error = nullptr);

} // namespace CsvUtil

#endif // CSVUTIL_H
