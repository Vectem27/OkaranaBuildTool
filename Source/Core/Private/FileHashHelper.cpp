#include "FileHashHelper.hpp"
#include "CoreException.hpp"
#include <fstream>
#include <vector>

#include "picosha2.hpp"

namespace OBT
{
    std::string ComputeFileHash(const std::filesystem::path& filePath)
    {
        std::ifstream file(filePath, std::ios::binary);

        if (!file)
            throw CoreException("Unable to open file : " + filePath.string());
        std::vector<unsigned char> hash;
        hash.reserve(picosha2::k_digest_size);
        picosha2::hash256(file, hash.begin(), hash.end());

        return picosha2::bytes_to_hex_string(hash.begin(), hash.end());
    }
}