#include "infra/mall/SageBcrypt.h"

#include "SageDefine.h"
#include "infra/mall/SageBcryptDefine.h"
#include "infra/mall/SageBlowfishTables.h"

#include <QByteArray>
#include <QChar>
#include <QLatin1Char>
#include <QRegularExpression>
#include <QString>

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <utility>

namespace {

struct SageBlowfishState
{
    std::array<std::uint32_t, SAGE_BLOWFISH_P_COUNT> m_p = SAGE_BLOWFISH_INITIAL_P;
    std::array<std::array<std::uint32_t, SAGE_BLOWFISH_S_BOX_SIZE>, SAGE_BLOWFISH_S_BOX_COUNT> m_s =
        SAGE_BLOWFISH_INITIAL_S;

    std::uint32_t lookup(int box, std::uint32_t value) const
    {
        const int shift = (SAGE_BLOWFISH_S_BOX_D - box) * SAGE_BYTE_BITS;
        return m_s[box][(value >> shift) & SAGE_BYTE_MASK];
    }

    std::uint32_t feistel(std::uint32_t value) const
    {
        return ((lookup(SAGE_BLOWFISH_S_BOX_A, value) + lookup(SAGE_BLOWFISH_S_BOX_B, value)) ^
                lookup(SAGE_BLOWFISH_S_BOX_C, value)) +
               lookup(SAGE_BLOWFISH_S_BOX_D, value);
    }

    void encrypt(std::uint32_t& left, std::uint32_t& right) const
    {
        for (int round = SAGE_FIRST_INDEX; round < SAGE_BLOWFISH_ROUNDS; ++round) {
            left ^= m_p[round];
            right ^= feistel(left);
            std::swap(left, right);
        }
        std::swap(left, right);
        right ^= m_p[SAGE_BLOWFISH_ROUNDS];
        left ^= m_p[SAGE_BLOWFISH_P_COUNT - SAGE_LAST_INDEX_OFFSET];
    }
};

std::uint32_t streamWord(const QByteArray& data, int& position)
{
    std::uint32_t word{};
    for (int byteIndex = SAGE_FIRST_INDEX; byteIndex < SAGE_BLOWFISH_WORD_BYTES; ++byteIndex) {
        if (position >= data.size()) {
            position = SAGE_FIRST_INDEX;
        }
        word = (word << SAGE_BYTE_BITS) | static_cast<std::uint32_t>(static_cast<unsigned char>(data.at(position)));
        ++position;
    }
    return word;
}

void mixSalt(const std::optional<QByteArray>& salt, int& saltPosition, std::uint32_t& left, std::uint32_t& right)
{
    if (!salt.has_value()) {
        return;
    }
    left ^= streamWord(*salt, saltPosition);
    right ^= streamWord(*salt, saltPosition);
}

template <std::size_t WordCount>
void refillWords(SageBlowfishState& state, std::array<std::uint32_t, WordCount>& words,
                 const std::optional<QByteArray>& salt, int& saltPosition, std::uint32_t& left, std::uint32_t& right)
{
    for (std::size_t index = SAGE_FIRST_INDEX; index < WordCount; index += SAGE_BLOWFISH_BLOCK_WORDS) {
        mixSalt(salt, saltPosition, left, right);
        state.encrypt(left, right);
        words[index] = left;
        words[index + SAGE_BLOWFISH_RIGHT_WORD] = right;
    }
}

void expandKey(SageBlowfishState& state, const std::optional<QByteArray>& salt, const QByteArray& key)
{
    int keyPosition = SAGE_FIRST_INDEX;
    for (std::uint32_t& entry : state.m_p) {
        entry ^= streamWord(key, keyPosition);
    }
    std::uint32_t left{};
    std::uint32_t right{};
    int saltPosition = SAGE_FIRST_INDEX;
    refillWords(state, state.m_p, salt, saltPosition, left, right);
    for (std::array<std::uint32_t, SAGE_BLOWFISH_S_BOX_SIZE>& box : state.m_s) {
        refillWords(state, box, salt, saltPosition, left, right);
    }
}

int base64Index(QChar character)
{
    const QByteArray alphabet(SAGE_BASE64_BCRYPT_ALPHABET);
    return alphabet.indexOf(character.toLatin1());
}

std::optional<QByteArray> decodeBase64(const QString& text, int byteCount)
{
    QByteArray bytes;
    std::uint32_t buffer{};
    int bufferedBits = SAGE_BASE64_BITS_NONE;
    int position = SAGE_FIRST_INDEX;
    while (bytes.size() < byteCount) {
        if (position >= text.size()) {
            return std::nullopt;
        }
        const int index = base64Index(text.at(position));
        ++position;
        if (index == SAGE_INDEX_NONE) {
            return std::nullopt;
        }
        buffer = (buffer << SAGE_BASE64_CHAR_BITS) | static_cast<std::uint32_t>(index);
        bufferedBits += SAGE_BASE64_CHAR_BITS;
        if (bufferedBits >= SAGE_BYTE_BITS) {
            bufferedBits -= SAGE_BYTE_BITS;
            bytes.append(static_cast<char>((buffer >> bufferedBits) & SAGE_BYTE_MASK));
        }
    }
    return bytes;
}

QString encodeBase64(const QByteArray& bytes)
{
    const QByteArray alphabet(SAGE_BASE64_BCRYPT_ALPHABET);
    QString text;
    std::uint32_t buffer{};
    int bufferedBits = SAGE_BASE64_BITS_NONE;
    for (const char byte : bytes) {
        buffer = (buffer << SAGE_BYTE_BITS) | static_cast<std::uint32_t>(static_cast<unsigned char>(byte));
        bufferedBits += SAGE_BYTE_BITS;
        while (bufferedBits >= SAGE_BASE64_CHAR_BITS) {
            bufferedBits -= SAGE_BASE64_CHAR_BITS;
            text.append(QLatin1Char(alphabet.at((buffer >> bufferedBits) & SAGE_BASE64_CHAR_MASK)));
        }
    }
    if (bufferedBits > SAGE_BASE64_BITS_NONE) {
        const int paddingBits = SAGE_BASE64_CHAR_BITS - bufferedBits;
        text.append(QLatin1Char(alphabet.at((buffer << paddingBits) & SAGE_BASE64_CHAR_MASK)));
    }
    return text;
}

QByteArray digestBytes(const std::array<std::uint32_t, SAGE_BCRYPT_CIPHER_WORDS>& cipher)
{
    QByteArray digest;
    for (const std::uint32_t word : cipher) {
        for (int byteIndex = SAGE_FIRST_INDEX; byteIndex < SAGE_BLOWFISH_WORD_BYTES; ++byteIndex) {
            const int shift = (SAGE_BLOWFISH_WORD_BYTES - SAGE_LAST_INDEX_OFFSET - byteIndex) * SAGE_BYTE_BITS;
            digest.append(static_cast<char>((word >> shift) & SAGE_BYTE_MASK));
        }
    }
    digest.truncate(SAGE_BCRYPT_HASH_BYTES);
    return digest;
}

}

bool SageBcrypt::hash(const QByteArray& password, const QString& setting, QString& outHash, QString& outError)
{
    static thread_local const QRegularExpression settingPrefixPattern(SAGE_BCRYPT_SETTING_PREFIX_PATTERN);
    if (setting.size() < SAGE_BCRYPT_PREFIX_CHARS + SAGE_BCRYPT_SALT_CHARS ||
        !settingPrefixPattern.match(setting).hasMatch()) {
        outError = SAGE_BCRYPT_ERROR_BAD_SETTING;
        return false;
    }
    bool isCostValid = false;
    const int cost = setting.mid(SAGE_BCRYPT_COST_OFFSET, SAGE_BCRYPT_COST_CHARS).toInt(&isCostValid);
    if (!isCostValid || cost < SAGE_BCRYPT_MIN_COST || cost > SAGE_BCRYPT_MAX_COST) {
        outError = SAGE_BCRYPT_ERROR_BAD_COST.arg(SAGE_BCRYPT_MIN_COST).arg(SAGE_BCRYPT_MAX_COST).arg(cost);
        return false;
    }
    const std::optional<QByteArray> salt =
        decodeBase64(setting.mid(SAGE_BCRYPT_PREFIX_CHARS, SAGE_BCRYPT_SALT_CHARS), SAGE_BCRYPT_SALT_BYTES);
    if (!salt.has_value()) {
        outError = SAGE_BCRYPT_ERROR_BAD_SALT;
        return false;
    }
    QByteArray key = password;
    key.append(char{});
    key.truncate(SAGE_BCRYPT_MAX_KEY_BYTES);

    SageBlowfishState state;
    expandKey(state, salt, key);
    const std::uint64_t rounds = SAGE_BCRYPT_ROUND_UNIT << cost;
    for (std::uint64_t round = SAGE_BCRYPT_ROUNDS_NONE; round < rounds; ++round) {
        expandKey(state, std::nullopt, key);
        expandKey(state, std::nullopt, *salt);
    }

    const QByteArray magic(SAGE_BCRYPT_MAGIC_TEXT);
    std::array<std::uint32_t, SAGE_BCRYPT_CIPHER_WORDS> cipher{};
    int magicPosition = SAGE_FIRST_INDEX;
    for (std::uint32_t& word : cipher) {
        word = streamWord(magic, magicPosition);
    }
    for (int round = SAGE_FIRST_INDEX; round < SAGE_BCRYPT_CIPHER_ROUNDS; ++round) {
        for (int index = SAGE_FIRST_INDEX; index < SAGE_BCRYPT_CIPHER_WORDS; index += SAGE_BLOWFISH_BLOCK_WORDS) {
            state.encrypt(cipher[index], cipher[index + SAGE_BLOWFISH_RIGHT_WORD]);
        }
    }

    outHash = setting.left(SAGE_BCRYPT_PREFIX_CHARS) + encodeBase64(*salt).left(SAGE_BCRYPT_SALT_CHARS) +
              encodeBase64(digestBytes(cipher));
    return true;
}
