#pragma once

#include <QByteArray>
#include <QDate>
#include <QDateTime>
#include <QTest>
#include <QTime>
#include <QtEnvironmentVariables>

namespace SageTestTimeZone {

inline constexpr char SAGE_TEST_TIME_ZONE_VARIABLE[] = "TZ";

class SageTestTimeZoneScope
{
public:
    explicit SageTestTimeZoneScope(const QByteArray& timeZone)
        : m_hasPreviousTimeZone(qEnvironmentVariableIsSet(SAGE_TEST_TIME_ZONE_VARIABLE))
        , m_previousTimeZone(qgetenv(SAGE_TEST_TIME_ZONE_VARIABLE))
    {
        qputenv(SAGE_TEST_TIME_ZONE_VARIABLE, timeZone);
    }

    ~SageTestTimeZoneScope()
    {
        if (m_hasPreviousTimeZone) {
            qputenv(SAGE_TEST_TIME_ZONE_VARIABLE, m_previousTimeZone);
            return;
        }
        qunsetenv(SAGE_TEST_TIME_ZONE_VARIABLE);
    }

    SageTestTimeZoneScope(const SageTestTimeZoneScope&) = delete;
    SageTestTimeZoneScope& operator=(const SageTestTimeZoneScope&) = delete;

private:
    bool m_hasPreviousTimeZone = false;
    QByteArray m_previousTimeZone{};
};

inline void addNonKstTimeZoneRows()
{
    QTest::addColumn<QByteArray>("timeZone");
    QTest::addColumn<int>("januaryOffsetSeconds");
    QTest::newRow("UTC") << QByteArray("UTC0") << 0;
    QTest::newRow("PST8PDT") << QByteArray("PST8PDT") << -28800;
}

inline int localJanuaryOffsetSeconds()
{
    return QDateTime(QDate(2026, 1, 15), QTime(12, 0)).offsetFromUtc();
}

}
