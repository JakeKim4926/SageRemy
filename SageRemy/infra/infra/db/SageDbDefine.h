#pragma once

#include <QString>

inline constexpr int SAGE_DB_BUSY_TIMEOUT_MS = 5000;
inline constexpr int SAGE_DB_SCHEMA_VERSION = 2;
inline constexpr int SAGE_DB_SCHEMA_VERSION_NONE = 0;
inline constexpr int SAGE_DB_SCHEMA_VERSION_OLD_SALES_FORMULA = 1;

inline const QString SAGE_DB_FILE_NAME = QStringLiteral("sageremy.db");
inline const QString SAGE_DB_DRIVER = QStringLiteral("QSQLITE");
inline const QString SAGE_DB_BUSY_TIMEOUT_OPTION = QStringLiteral("QSQLITE_BUSY_TIMEOUT=%1");
inline const QString SAGE_DB_CONNECTION_NAME_PREFIX = QStringLiteral("sage-db-");

inline const QString SAGE_DB_ERROR_DIRECTORY_NOT_FOUND = QStringLiteral("DB 폴더 경로를 찾을 수 없습니다. DBPath=%1");
inline const QString SAGE_DB_ERROR_DIRECTORY_IS_FILE =
    QStringLiteral("동일한 이름의 파일이 존재하여 폴더를 만들 수 없습니다.");
inline const QString SAGE_DB_ERROR_CREATE_DIRECTORY = QStringLiteral("폴더 생성 실패.");
inline const QString SAGE_DB_ERROR_PATH_DETAIL_FORMAT = QStringLiteral("Path=%1");
inline const QString SAGE_DB_ERROR_OPEN = QStringLiteral("SQLite DB 열기 실패.");
inline const QString SAGE_DB_ERROR_OPEN_DETAIL_FORMAT = QStringLiteral("DBPath=%1, Error=%2");
inline const QString SAGE_DB_ERROR_NEWER_SCHEMA =
    QStringLiteral("매출 기록 파일을 더 새 버전의 SageRemy가 만들었습니다. 새 버전을 설치한 뒤 다시 실행하세요. "
                   "DBPath=%1, SchemaVersion=%2, AppSchemaVersion=%3");
inline const QString SAGE_DB_ERROR_EXECUTE = QStringLiteral("SQLite SQL 실행 실패.");
inline const QString SAGE_DB_ERROR_SQL_DETAIL_FORMAT = QStringLiteral("Error=%1");
inline const QString SAGE_DB_ERROR_HOUR_BIN_COUNT = QStringLiteral("시간 칸이 %1개가 아닙니다.");
inline const QString SAGE_DB_ERROR_HOUR_BIN_COUNT_DETAIL_FORMAT = QStringLiteral("Date=%1, Count=%2");
