#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace rlupk {

using AesKey = std::array<std::uint8_t, 32>;

// AES-256 in ECB mode without padding, which is what Rocket League uses.
class Aes256Decryptor {
public:
    explicit Aes256Decryptor(const AesKey& key);

    // Decrypts in place. The size has to be a multiple of BLOCK_SIZE.
    void decrypt(std::uint8_t* data, std::size_t size) const;

    static constexpr std::size_t BLOCK_SIZE = 16;

private:
    static constexpr int ROUNDS = 14;

    void decryptBlock(std::uint8_t* block) const;

    std::array<std::uint8_t, BLOCK_SIZE * (ROUNDS + 1)> mRoundKeys;
};

}
