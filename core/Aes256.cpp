#include "Aes256.hpp"

#include <algorithm>

namespace rlupk {

namespace {

using Table = std::array<std::uint8_t, 256>;

// Multiplication in AES's finite field
std::uint8_t multiply(std::uint8_t a, std::uint8_t b) {
    std::uint8_t product = 0;
    for (; b != 0; b >>= 1) {
        if (b & 1) {
            product ^= a;
        }
        a = std::uint8_t((a << 1) ^ (a & 0x80 ? 0x1B : 0));
    }
    return product;
}

struct Tables {
    Table sbox;
    Table inverseSbox;
    Table times9;
    Table times11;
    Table times13;
    Table times14;

    Tables() {
        // p runs through all values except 0 by multiplying with 3, while q is always 1 / p
        std::uint8_t p = 1;
        std::uint8_t q = 1;
        do {
            p = multiply(p, 3);
            q = multiply(q, 0xF6);    // 1 / 3
            const auto rotate = [q](int bits) { return (q << bits) | (q >> (8 - bits)); };
            sbox[p] = std::uint8_t(q ^ rotate(1) ^ rotate(2) ^ rotate(3) ^ rotate(4) ^ 0x63);
        } while (p != 1);
        sbox[0] = 0x63;

        for (int i = 0; i < 256; ++i) {
            const auto value = std::uint8_t(i);
            inverseSbox[sbox[i]] = value;
            times9[i] = multiply(value, 9);
            times11[i] = multiply(value, 11);
            times13[i] = multiply(value, 13);
            times14[i] = multiply(value, 14);
        }
    }
};

const Tables& tables() {
    static const Tables instance;
    return instance;
}

}

Aes256Decryptor::Aes256Decryptor(const AesKey& key) {
    const Table& sbox = tables().sbox;
    std::copy(key.begin(), key.end(), mRoundKeys.begin());

    std::uint8_t roundConstant = 1;
    for (std::size_t i = key.size(); i < mRoundKeys.size(); i += 4) {
        std::array<std::uint8_t, 4> word;
        std::copy_n(mRoundKeys.begin() + i - 4, 4, word.begin());

        if (i % key.size() == 0) {
            std::rotate(word.begin(), word.begin() + 1, word.end());
        }
        if (i % 16 == 0) {
            for (std::uint8_t& byte : word) {
                byte = sbox[byte];
            }
        }
        if (i % key.size() == 0) {
            word[0] ^= roundConstant;
            roundConstant = multiply(roundConstant, 2);
        }

        for (std::size_t j = 0; j < 4; ++j) {
            mRoundKeys[i + j] = mRoundKeys[i + j - key.size()] ^ word[j];
        }
    }
}

void Aes256Decryptor::decrypt(std::uint8_t* data, std::size_t size) const {
    for (std::size_t i = 0; i + BLOCK_SIZE <= size; i += BLOCK_SIZE) {
        decryptBlock(data + i);
    }
}

void Aes256Decryptor::decryptBlock(std::uint8_t* block) const {
    const Tables& t = tables();
    const auto addRoundKey = [this, block](int round) {
        for (std::size_t i = 0; i < BLOCK_SIZE; ++i) {
            block[i] ^= mRoundKeys[round * BLOCK_SIZE + i];
        }
    };

    addRoundKey(ROUNDS);
    for (int round = ROUNDS - 1; round >= 0; --round) {
        // The bytes are in columns of 4. Row r moves r columns to the right.
        std::array<std::uint8_t, BLOCK_SIZE> shifted;
        for (std::size_t i = 0; i < BLOCK_SIZE; ++i) {
            shifted[(i + 4 * (i % 4)) % BLOCK_SIZE] = t.inverseSbox[block[i]];
        }
        std::copy(shifted.begin(), shifted.end(), block);

        addRoundKey(round);
        if (round == 0) {
            break;
        }

        for (std::uint8_t* c = block; c != block + BLOCK_SIZE; c += 4) {
            const std::uint8_t c0 = c[0], c1 = c[1], c2 = c[2], c3 = c[3];
            c[0] = t.times14[c0] ^ t.times11[c1] ^ t.times13[c2] ^ t.times9[c3];
            c[1] = t.times9[c0] ^ t.times14[c1] ^ t.times11[c2] ^ t.times13[c3];
            c[2] = t.times13[c0] ^ t.times9[c1] ^ t.times14[c2] ^ t.times11[c3];
            c[3] = t.times11[c0] ^ t.times13[c1] ^ t.times9[c2] ^ t.times14[c3];
        }
    }
}

}
