#ifndef DBCONFIG_H
#define DBCONFIG_H

#include <QString>

// MySQL 连接配置：换电脑或改密码时只需要修改这里
namespace DbConfig
{
inline QString host()     { return QStringLiteral("127.0.0.1"); }
inline int     port()     { return 3306; }
inline QString database() { return QStringLiteral("hospital"); }
inline QString user()     { return QStringLiteral("root"); }
inline QString password() { return QStringLiteral("111111"); }
}

#endif // DBCONFIG_H
