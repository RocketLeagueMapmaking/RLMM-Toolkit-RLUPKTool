#include "KeyParser.hpp"

#include <QByteArray>
#include <QRegularExpression>
#include <QStringList>

#include <algorithm>
#include <optional>

namespace {

std::optional<rlupk::AesKey> parseKey(const QString& line) {
    static const QRegularExpression arrayByte("\\b0x([0-9A-Fa-f]{2})\\b");
    static const QRegularExpression hex("^[0-9A-Fa-f]{64}$");

    QByteArray bytes;
    if (hex.match(line).hasMatch()) {
        bytes = QByteArray::fromHex(line.toLatin1());
    }
    else if (line.contains(arrayByte)) {
        for (const QRegularExpressionMatch& match : arrayByte.globalMatch(line)) {
            bytes += QByteArray::fromHex(match.captured(1).toLatin1());
        }
    }
    else {
        bytes = QByteArray::fromBase64Encoding(line.toLatin1(), QByteArray::AbortOnBase64DecodingErrors).decoded;
    }

    rlupk::AesKey key;
    if (std::size_t(bytes.size()) != key.size()) {
        return std::nullopt;
    }
    std::copy(bytes.begin(), bytes.end(), key.begin());
    return key;
}

}

ParsedKeys parseKeys(const QString& text) {
    ParsedKeys parsed;
    const QStringList lines = text.split('\n');
    for (int i = 0; i < lines.size(); ++i) {
        const QString line = lines[i].trimmed();
        if (line.isEmpty()) {
            continue;
        }
        if (const auto key = parseKey(line)) {
            parsed.keys.push_back(*key);
        }
        else if (parsed.badLine == 0) {
            parsed.badLine = i + 1;
        }
    }
    return parsed;
}
