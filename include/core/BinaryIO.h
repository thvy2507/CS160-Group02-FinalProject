/**
 * @file BinaryIO.h
 * @author TV1
 * @brief Field-by-field binary I/O helpers
 */
#pragma once

#include <cstdint>
#include <istream>
#include <ostream>
#include <string>

namespace BinaryIO {
    bool fileExists(const std::string& filePath);

    bool writeInt32(std::ostream& out, int32_t value);
    bool writeUint32(std::ostream& out, uint32_t value);
    bool writeInt64(std::ostream& out, int64_t value);
    bool writeUint8(std::ostream& out, uint8_t value);

    bool readInt32(std::istream& in, int32_t& value);
    bool readUint32(std::istream& in, uint32_t& value);
    bool readInt64(std::istream& in, int64_t& value);
    bool readUint8(std::istream& in, uint8_t& value);
}
