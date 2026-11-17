#pragma once

#include <QByteArray>
#include <QFile>
#include <QFileDevice>
#include <QIODevice>
#include <QString>

namespace SageTestMallFile {

inline const QFileDevice::Permissions SAGE_TEST_READ_ONLY_PERMISSIONS = QFileDevice::ReadOwner | QFileDevice::ReadUser;
inline const QFileDevice::Permissions SAGE_TEST_WRITE_PERMISSIONS = QFileDevice::WriteOwner | QFileDevice::WriteUser;

inline bool writeIni(const QString& filePath, const QByteArray& content)
{
    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        return false;
    }
    return file.write(content) == content.size();
}

}
