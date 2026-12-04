/**
 * @file BinaryIO.cpp
 * @author TV1 (Mocked for TV2)
 * @brief Binary I/O utilities implementation
 */
#include <sys/stat.h>
#include "core/BinaryIO.h"

namespace BinaryIO {
    bool fileExists(const std::string& filepath) {
        struct stat stat_buf;
        return (stat(filepath.c_str(), &stat_buf) == 0);
    }
    
    bool writeInt32(std::ostream& os, int32_t val) {
        return os.write(reinterpret_cast<const char*>(&val), sizeof(val)).good();
    }
    bool writeUint32(std::ostream& os, uint32_t val) {
        return os.write(reinterpret_cast<const char*>(&val), sizeof(val)).good();
    }
    bool writeInt64(std::ostream& os, int64_t val) {
        return os.write(reinterpret_cast<const char*>(&val), sizeof(val)).good();
    }
    bool writeUint8(std::ostream& os, uint8_t val) {
        return os.write(reinterpret_cast<const char*>(&val), sizeof(val)).good();
    }

    bool readInt32(std::istream& is, int32_t& val) {
        return is.read(reinterpret_cast<char*>(&val), sizeof(val)).good();
    }
    bool readUint32(std::istream& is, uint32_t& val) {
        return is.read(reinterpret_cast<char*>(&val), sizeof(val)).good();
    }
    bool readInt64(std::istream& is, int64_t& val) {
        return is.read(reinterpret_cast<char*>(&val), sizeof(val)).good();
    }
    bool readUint8(std::istream& is, uint8_t& val) {
        return is.read(reinterpret_cast<char*>(&val), sizeof(val)).good();
    }
}
