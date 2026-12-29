#pragma once

#include <QString>

#include <vector>

#include "Aes256.hpp"

struct ParsedKeys {
    std::vector<rlupk::AesKey> keys;
    int badLine = 0;    // The first line that is not a key, counting from 1, or 0
};

// Reads one key per line, as Base64 (like RLUPKT's keys.txt), as hex, or as an array in C# or C++.
ParsedKeys parseKeys(const QString& text);
