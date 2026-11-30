#ifndef STUDENTINFO_H
#define STUDENTINFO_H

#include <QString>

namespace StudentInfo
{
inline QString name()
{
    return QStringLiteral("请填写姓名");
}

inline QString id()
{
    return QStringLiteral("请填写学号");
}

inline QString displayText()
{
    return QStringLiteral("开发者：%1    学号：%2").arg(name(), id());
}
}

#endif // STUDENTINFO_H
