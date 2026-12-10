/**
 * @file BinaryIO.cpp
 * @author TV1
 * @brief Field-by-field binary I/O implementation
 */
#include "core/BinaryIO.h"

#include <sys/stat.h>

namespace BinaryIO {
    bool fileExists(const std::string& filePath) {
        struct stat info;
        return stat(filePath.c_str(), &info) == 0;
    }

    bool writeInt32(std::ostream& out, int32_t value) {
        return out.write(reinterpret_cast<const char*>(&value), sizeof(value)).good();
    }

    bool writeUint32(std::ostream& out, uint32_t value) {
        return out.write(reinterpret_cast<const char*>(&value), sizeof(value)).good();
    }

    bool writeInt64(std::ostream& out, int64_t value) {
        return out.write(reinterpret_cast<const char*>(&value), sizeof(value)).good();
    }

    bool writeUint8(std::ostream& out, uint8_t value) {
        return out.write(reinterpret_cast<const char*>(&value), sizeof(value)).good();
    }

    bool readInt32(std::istream& in, int32_t& value) {
        return in.read(reinterpret_cast<char*>(&value), sizeof(value)).good();
    }

    bool readUint32(std::istream& in, uint32_t& value) {
        return in.read(reinterpret_cast<char*>(&value), sizeof(value)).good();
    }

    bool readInt64(std::istream& in, int64_t& value) {
        return in.read(reinterpret_cast<char*>(&value), sizeof(value)).good();
    }

    bool readUint8(std::istream& in, uint8_t& value) {
        return in.read(reinterpret_cast<char*>(&value), sizeof(value)).good();
    }
}
