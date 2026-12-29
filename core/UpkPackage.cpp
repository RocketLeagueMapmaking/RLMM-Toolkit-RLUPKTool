#include "UpkPackage.hpp"

#include "miniz.h"

#include <cstring>
#include <fstream>
#include <optional>
#include <type_traits>

namespace rlupk {

namespace {

const std::uint32_t PACKAGE_TAG = 0x9E2A83C1;    // Also at the start of every compressed chunk
const std::uint32_t COMPRESS_ZLIB = 0x01;
const std::uint16_t LARGE_OFFSETS_VERSION = 22;  // Offsets have 64 bits from this licensee version on

struct Chunk {
    std::int64_t uncompressedOffset = 0;
    std::int32_t uncompressedSize = 0;
    std::int64_t compressedOffset = 0;
    std::int32_t compressedSize = 0;
};

struct Block {
    std::int32_t compressedSize = 0;
    std::int32_t uncompressedSize = 0;
};

// ---------- reading ----------

void readBytes(std::istream& in, void* data, std::int64_t size) {
    if (!in.read(static_cast<char*>(data), std::streamsize(size))) {
        throw PackageError("The file ends too early");
    }
}

template <typename T>
T read(std::istream& in) {
    static_assert(std::is_arithmetic_v<T>);
    T value;
    readBytes(in, &value, sizeof(value));
    return value;
}

void skip(std::istream& in, std::int64_t size) {
    // Unlike seeking, this notices the end of the file
    if (!in.ignore(std::streamsize(size)) || in.gcount() != size) {
        throw PackageError("The file ends too early");
    }
}

void skipString(std::istream& in) {
    const std::int64_t length = read<std::int32_t>(in);
    skip(in, length >= 0 ? length : -length * 2);    // Negative lengths are for UTF-16
}

template <typename SkipElement>
void skipArray(std::istream& in, SkipElement skipElement) {
    const auto count = read<std::int32_t>(in);
    if (count < 0) {
        throw PackageError("The summary is damaged");
    }
    for (std::int32_t i = 0; i < count; ++i) {
        skipElement();
    }
}

std::int64_t sizeOf(std::istream& in) {
    in.seekg(0, std::ios::end);
    return in.tellg();
}

// Reads from the decrypted data. Bad positions are normal in there, as the key may be wrong.
class Cursor {
public:
    Cursor(const std::vector<std::uint8_t>& data, std::int64_t position) :
        mData(data),
        mPosition(position)
    {
    }

    template <typename T>
    std::optional<T> read() {
        const auto size = std::int64_t(sizeof(T));
        if (mPosition < 0 || mPosition > std::int64_t(mData.size()) - size) {
            mPosition = -1;    // A smaller value may still fit, but would be the wrong one
            return std::nullopt;
        }
        T value;
        std::memcpy(&value, mData.data() + mPosition, sizeof(T));
        mPosition += size;
        return value;
    }

    std::optional<std::int64_t> readOffset(bool isLarge) {
        if (isLarge) {
            return read<std::int64_t>();
        }
        return read<std::int32_t>();
    }

    void skip(std::int64_t size) {
        if (mPosition >= 0) {
            mPosition += size;
        }
    }

private:
    const std::vector<std::uint8_t>& mData;
    std::int64_t mPosition;
};

// ---------- decrypting ----------

std::vector<std::uint8_t> decryptHeader(const std::vector<std::uint8_t>& encrypted, const AesKey& key) {
    std::vector<std::uint8_t> data = encrypted;
    Aes256Decryptor(key).decrypt(data.data(), data.size());
    return data;
}

// The decrypted data starts with the table of names, so it has to start with a string.
bool startsWithName(const std::vector<std::uint8_t>& data) {
    const int maxLength = 1024;

    Cursor cursor(data, 0);
    const std::int32_t length = cursor.read<std::int32_t>().value_or(0);
    if (length < 0) {
        cursor.skip((-std::int64_t(length) - 1) * 2);
        return length >= -maxLength && cursor.read<std::uint16_t>() == std::uint16_t(0);
    }
    if (length < 2 || length > maxLength) {
        return false;
    }
    for (std::int32_t i = 0; i < length - 1; ++i) {
        const std::uint8_t character = cursor.read<std::uint8_t>().value_or(0);
        if (character < 0x20 || character == 0x7F) {
            return false;
        }
    }
    return cursor.read<std::uint8_t>() == std::uint8_t(0);
}

bool hasTag(std::istream& in, std::int64_t offset, std::int64_t fileSize) {
    if (offset < 0 || offset > fileSize - 16) {
        return false;
    }
    in.seekg(offset);
    return read<std::uint32_t>(in) == PACKAGE_TAG;
}

// The table counts as valid if every entry leads to a compressed chunk.
std::optional<std::vector<Chunk>> readChunkTable(const std::vector<std::uint8_t>& data, const PackageSummary& summary,
    int padding, std::istream& in, std::int64_t fileSize) {
    const bool isLarge = summary.licenseeVersion >= LARGE_OFFSETS_VERSION;

    Cursor cursor(data, summary.chunkTableOffset);
    const std::int32_t count = cursor.read<std::int32_t>().value_or(0);
    if (count <= 0) {
        return std::nullopt;
    }

    std::vector<Chunk> chunks;
    for (std::int32_t i = 0; i < count; ++i) {
        const auto uncompressedOffset = cursor.readOffset(isLarge);
        const auto uncompressedSize = cursor.read<std::int32_t>();
        const auto compressedOffset = cursor.readOffset(isLarge);
        const auto compressedSize = cursor.read<std::int32_t>();
        if (!compressedSize || *uncompressedOffset < summary.nameOffset || !hasTag(in, *compressedOffset, fileSize)) {
            return std::nullopt;
        }
        chunks.push_back({ *uncompressedOffset, *uncompressedSize, *compressedOffset, *compressedSize });
        cursor.skip(padding);
    }
    return chunks;
}

// Newer packages have 12 more bytes after each entry. There is no known version number that tells
// them apart, so see which one works.
std::optional<std::vector<Chunk>> findChunks(const std::vector<std::uint8_t>& data, const PackageSummary& summary,
    std::istream& in, std::int64_t fileSize) {
    for (int padding : { 12, 0 }) {
        if (auto chunks = readChunkTable(data, summary, padding, in, fileSize)) {
            return chunks;
        }
    }
    return std::nullopt;
}

// ---------- decompressing ----------

// Returns false if it was canceled.
bool decompressChunk(std::istream& in, std::ostream& out, const Chunk& chunk, std::int64_t fileSize,
    const CancelCheck& isCanceled) {
    in.seekg(chunk.compressedOffset + 8);    // After the tag and the size of the blocks
    skip(in, 4);                             // Compressed size of all blocks
    const auto totalSize = read<std::int32_t>(in);

    std::vector<Block> blocks;
    for (std::int64_t size = 0; size < totalSize; size += blocks.back().uncompressedSize) {
        Block block;
        block.compressedSize = read<std::int32_t>(in);
        block.uncompressedSize = read<std::int32_t>(in);
        if (block.compressedSize <= 0 || block.compressedSize > fileSize
            || block.uncompressedSize <= 0 || block.uncompressedSize > totalSize - size) {
            throw PackageError("A compressed chunk is damaged");
        }
        blocks.push_back(block);
    }

    out.seekp(chunk.uncompressedOffset);
    std::vector<std::uint8_t> compressed;
    std::vector<std::uint8_t> uncompressed;
    for (const Block& block : blocks) {
        if (isCanceled && isCanceled()) {
            return false;
        }

        compressed.resize(std::size_t(block.compressedSize));
        readBytes(in, compressed.data(), block.compressedSize);

        uncompressed.resize(std::size_t(block.uncompressedSize));
        auto size = mz_ulong(uncompressed.size());
        if (mz_uncompress(uncompressed.data(), &size, compressed.data(), mz_ulong(compressed.size())) != MZ_OK
            || size != uncompressed.size()) {
            throw PackageError("A compressed chunk is damaged");
        }
        out.write(reinterpret_cast<const char*>(uncompressed.data()), std::streamsize(uncompressed.size()));
    }
    return true;
}

}

// ---------- summary ----------

bool PackageSummary::isCompressed() const {
    return compressionFlags & COMPRESS_ZLIB;
}

std::int32_t PackageSummary::encryptedSize() const {
    const std::int64_t size = std::int64_t(totalHeaderSize) - garbageSize - nameOffset;
    const std::int64_t rounded = (size + 15) & ~std::int64_t(15);
    return size > 0 && rounded <= INT32_MAX ? std::int32_t(rounded) : 0;
}

PackageSummary readSummary(std::istream& in) {
    in.seekg(0);
    if (read<std::uint32_t>(in) != PACKAGE_TAG) {
        throw PackageError("This is not an Unreal Engine package");
    }

    PackageSummary summary;
    summary.fileVersion = read<std::uint16_t>(in);
    summary.licenseeVersion = read<std::uint16_t>(in);
    summary.totalHeaderSize = read<std::int32_t>(in);
    skipString(in);    // Folder name
    skip(in, 4);       // Package flags

    summary.nameCount = read<std::int32_t>(in);
    summary.nameOffset = read<std::int32_t>(in);
    summary.exportCount = read<std::int32_t>(in);
    summary.exportOffset = read<std::int32_t>(in);
    summary.importCount = read<std::int32_t>(in);
    summary.importOffset = read<std::int32_t>(in);
    summary.dependsOffset = read<std::int32_t>(in);
    skip(in, 16);                                  // Offsets and counts of GUIDs and thumbnails
    skip(in, 16);                                  // GUID
    skipArray(in, [&in]() { skip(in, 12); });      // Generations
    skip(in, 8);                                   // Engine and cooker version

    summary.compressionFlags = read<std::uint32_t>(in);
    // Rocket League has the chunks in the encrypted data, so this one is not used
    const int chunkSize = summary.licenseeVersion >= LARGE_OFFSETS_VERSION ? 24 : 16;
    skipArray(in, [&in, chunkSize]() { skip(in, chunkSize); });

    skip(in, 4);                                   // Package source
    skipArray(in, [&in]() { skipString(in); });    // Additional packages to cook
    skipArray(in, [&in]() {                        // Texture allocations
        skip(in, 20);
        skipArray(in, [&in]() { skip(in, 4); });
        });

    // Without Rocket League's three numbers, the names follow right here
    if (std::int64_t(in.tellg()) + 12 <= summary.nameOffset) {
        summary.garbageSize = read<std::int32_t>(in);
        summary.chunkTableOffset = read<std::int32_t>(in);
        summary.lastBlockSize = read<std::int32_t>(in);
        summary.isEncrypted = true;
    }
    return summary;
}

// ---------- packages ----------

DecryptResult decryptPackage(std::istream& in, std::ostream& out, const std::vector<AesKey>& keys,
    const CancelCheck& isCanceled) {
    const std::int64_t fileSize = sizeOf(in);
    const PackageSummary summary = readSummary(in);
    if (!summary.isEncrypted) {
        return DecryptResult::NotEncrypted;
    }

    const std::int64_t encryptedSize = summary.encryptedSize();
    if (encryptedSize == 0 || encryptedSize > fileSize - summary.nameOffset) {
        throw PackageError("The summary is damaged");
    }
    std::vector<std::uint8_t> encrypted(static_cast<std::size_t>(encryptedSize));
    in.seekg(summary.nameOffset);
    readBytes(in, encrypted.data(), encryptedSize);

    std::vector<std::uint8_t> header;
    std::vector<Chunk> chunks;
    for (const AesKey& key : keys) {
        std::vector<std::uint8_t> data = decryptHeader(encrypted, key);
        if (!summary.isCompressed()) {
            if (startsWithName(data)) {
                header = std::move(data);
                break;
            }
        }
        else if (auto found = findChunks(data, summary, in, fileSize)) {
            header = std::move(data);
            chunks = std::move(*found);
            break;
        }
        else if (startsWithName(data)) {
            // Do not blame the key for a format that changed
            throw PackageError("The key fits, but the table of compressed chunks has an unknown format");
        }
    }
    if (header.empty()) {
        return DecryptResult::NoMatchingKey;
    }

    // Start with a copy, and replace what was encrypted or compressed
    in.seekg(0);
    out.seekp(0);
    out << in.rdbuf();
    in.clear();
    out.seekp(summary.nameOffset);
    out.write(reinterpret_cast<const char*>(header.data()), std::streamsize(header.size()));

    for (const Chunk& chunk : chunks) {
        if (!decompressChunk(in, out, chunk, fileSize, isCanceled)) {
            return DecryptResult::Canceled;
        }
    }

    if (!out.flush()) {
        throw PackageError("The output could not be written");
    }
    return DecryptResult::Decrypted;
}

DecryptResult decryptFile(const std::filesystem::path& input, const std::filesystem::path& output,
    const std::vector<AesKey>& keys, const CancelCheck& isCanceled) {
    std::ifstream in(input, std::ios::binary);
    if (!in) {
        throw PackageError("The file could not be opened");
    }

    std::filesystem::path unfinished = output;
    unfinished += ".part";

    // Deletes the unfinished file, no matter how this ends. After renaming, there is none.
    struct Cleanup {
        const std::filesystem::path& path;
        ~Cleanup() {
            std::error_code ignored;
            std::filesystem::remove(path, ignored);
        }
    } cleanup{ unfinished };

    DecryptResult result;
    {
        std::ofstream out(unfinished, std::ios::binary | std::ios::trunc);
        if (!out) {
            throw PackageError("The output could not be written");
        }
        result = decryptPackage(in, out, keys, isCanceled);
    }
    if (result == DecryptResult::Decrypted) {
        std::filesystem::rename(unfinished, output);
    }
    return result;
}

}
