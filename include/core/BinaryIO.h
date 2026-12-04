/**
 * @file BinaryIO.h
 * @author TV1 (Mocked for TV2)
 * @brief Binary I/O utilities for field-by-field serialization
 */
#ifndef CORE_BINARY_IO_H
#define CORE_BINARY_IO_H

#include <cstddef>
#include <cstdint>
#include <string>
#include <iostream>

namespace BinaryIO {
    bool fileExists(const std::string& filepath);
    
    // Field-by-field write utilities
    bool writeInt32(std::ostream& os, int32_t val);
    bool writeUint32(std::ostream& os, uint32_t val);
    bool writeInt64(std::ostream& os, int64_t val);
    bool writeUint8(std::ostream& os, uint8_t val);

    // Field-by-field read utilities
    bool readInt32(std::istream& is, int32_t& val);
    bool readUint32(std::istream& is, uint32_t& val);
    bool readInt64(std::istream& is, int64_t& val);
    bool readUint8(std::istream& is, uint8_t& val);
}

#endif
