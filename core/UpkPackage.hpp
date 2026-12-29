#pragma once

#include "Aes256.hpp"

#include <cstdint>
#include <filesystem>
#include <functional>
#include <iosfwd>
#include <stdexcept>
#include <vector>

namespace rlupk {

// The package is damaged, or in a format that is not known.
class PackageError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

// The part of a package's summary that is needed to decrypt it. It is never encrypted itself.
struct PackageSummary {
    std::uint16_t fileVersion = 0;
    std::uint16_t licenseeVersion = 0;
    std::int32_t totalHeaderSize = 0;

    std::int32_t nameCount = 0;
    std::int32_t nameOffset = 0;      // The encrypted data starts here
    std::int32_t exportCount = 0;
    std::int32_t exportOffset = 0;
    std::int32_t importCount = 0;
    std::int32_t importOffset = 0;
    std::int32_t dependsOffset = 0;

    std::uint32_t compressionFlags = 0;

    // Only Rocket League has these, so they stay 0 in packages from UDK
    std::int32_t garbageSize = 0;
    std::int32_t chunkTableOffset = 0;    // In the decrypted data
    std::int32_t lastBlockSize = 0;

    bool isEncrypted = false;

    bool isCompressed() const;
    std::int32_t encryptedSize() const;
};

enum class DecryptResult {
    Decrypted,
    NotEncrypted,
    NoMatchingKey,
    Canceled
};

// Asked regularly during the work. Return true to stop.
using CancelCheck = std::function<bool()>;

PackageSummary readSummary(std::istream& in);

// Writes the package with everything decrypted and decompressed. Tries the keys in order. Nothing
// is written before one of them fits. Throws a PackageError if the package cannot be read.
DecryptResult decryptPackage(std::istream& in, std::ostream& out, const std::vector<AesKey>& keys,
    const CancelCheck& isCanceled = {});

// The same with files. The output only appears, or replaces an older one, when it is complete.
DecryptResult decryptFile(const std::filesystem::path& input, const std::filesystem::path& output,
    const std::vector<AesKey>& keys, const CancelCheck& isCanceled = {});

}
