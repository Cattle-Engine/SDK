#include "ce_sdk/sha256.hpp"

#include <format>
#include <fstream>
#include <memory>
#include <vector>

#include <openssl/evp.h>

namespace CESDK {
    std::optional<std::string> Sha256File(const std::filesystem::path& path) {
        std::ifstream file(path, std::ios::binary);
        std::unique_ptr<EVP_MD_CTX, decltype(&EVP_MD_CTX_free)> context(EVP_MD_CTX_new(), &EVP_MD_CTX_free);

        if (!file || !context || EVP_DigestInit_ex(context.get(), EVP_sha256(), nullptr) != 1) {
            return std::nullopt;
        }

        std::vector<char> buffer(65536);

        while (file) {
            file.read(buffer.data(), static_cast<std::streamsize>(buffer.size()));

            if (EVP_DigestUpdate(context.get(), buffer.data(), static_cast<size_t>(file.gcount())) != 1) {
                return std::nullopt;
            }
        }

        unsigned char digest[EVP_MAX_MD_SIZE];
        unsigned int length = 0;

        if (file.bad() || EVP_DigestFinal_ex(context.get(), digest, &length) != 1) {
            return std::nullopt;
        }

        std::string hex;

        for (unsigned int i = 0; i < length; ++i) {
            hex += std::format("{:02x}", digest[i]);
        }

        return hex;
    }
}
