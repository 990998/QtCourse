#include "csvutil.h"

#include <QFile>
#include <QTextStream>

namespace CsvUtil {

QString escapeField(const QString &value)
{
    if (value.contains(QLatin1Char('"')) || value.contains(QLatin1Char(','))
        || value.contains(QLatin1Char('\n')) || value.contains(QLatin1Char('\r'))) {
        QString escaped = value;
        escaped.replace(QLatin1String("\""), QLatin1String("\"\""));
        return QLatin1Char('"') + escaped + QLatin1Char('"');
    }
    return value;
}

bool writeRows(const QString &filePath, const QStringList &header,
               const QList<QStringList> &rows, QString *error)
{
    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
        if (error)
            *error = file.errorString();
        return false;
    }

    QTextStream stream(&file);
    stream.setCodec("UTF-8");
    stream.setGenerateByteOrderMark(true);

    QStringList escapedHeader;
    for (const QString &field : header)
        escapedHeader.append(escapeField(field));
    stream << escapedHeader.join(QLatin1Char(',')) << '\n';

    for (const QStringList &row : rows) {
        QStringList escapedRow;
        for (const QString &field : row)
            escapedRow.append(escapeField(field));
        stream << escapedRow.join(QLatin1Char(',')) << '\n';
    }

    stream.flush();
    if (file.error() != QFile::NoError) {
        if (error)
            *error = file.errorString();
        return false;
    }
    return true;
}

} // namespace CsvUtil
