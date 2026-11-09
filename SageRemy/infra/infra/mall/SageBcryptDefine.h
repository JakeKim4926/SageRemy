#pragma once

#include <QString>

#include <cstdint>

inline constexpr int SAGE_BYTE_BITS = 8;
inline constexpr std::uint32_t SAGE_BYTE_MASK = 0xFF;
inline const QString SAGE_BCRYPT_ERROR_BAD_SETTING = QStringLiteral("bcrypt 설정 형식이 올바르지 않습니다.");
inline const QString SAGE_BCRYPT_ERROR_BAD_COST = QStringLiteral("bcrypt cost는 %1 ~ %2만 받습니다. Cost=%3");
inline const QString SAGE_BCRYPT_ERROR_BAD_SALT = QStringLiteral("bcrypt salt 형식이 올바르지 않습니다.");
inline const QString SAGE_BCRYPT_SETTING_PREFIX_PATTERN = QStringLiteral("^[$]2[aby][$][0-9]{2}[$]");
inline constexpr int SAGE_BCRYPT_SALT_BYTES = 16;
inline constexpr int SAGE_BCRYPT_SALT_CHARS = 22;
inline constexpr int SAGE_BCRYPT_PREFIX_CHARS = 7;
inline constexpr int SAGE_BCRYPT_COST_OFFSET = 4;
inline constexpr int SAGE_BCRYPT_COST_CHARS = 2;
inline constexpr int SAGE_BCRYPT_MIN_COST = 4;
inline constexpr int SAGE_BCRYPT_MAX_COST = 12;
inline constexpr std::uint64_t SAGE_BCRYPT_ROUNDS_NONE = 0;
inline constexpr std::uint64_t SAGE_BCRYPT_ROUND_UNIT = 1;
inline constexpr int SAGE_BCRYPT_MAX_KEY_BYTES = 72;
inline constexpr int SAGE_BCRYPT_CIPHER_WORDS = 6;
inline constexpr int SAGE_BCRYPT_CIPHER_ROUNDS = 64;
inline constexpr int SAGE_BCRYPT_HASH_BYTES = 23;
inline constexpr char SAGE_BCRYPT_MAGIC_TEXT[] = "OrpheanBeholderScryDoubt";

inline constexpr char SAGE_BASE64_BCRYPT_ALPHABET[] =
    "./ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789";
inline constexpr int SAGE_BASE64_CHAR_BITS = 6;
inline constexpr std::uint32_t SAGE_BASE64_CHAR_MASK = 0x3F;
inline constexpr int SAGE_BASE64_BITS_NONE = 0;
