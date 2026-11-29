/**
 * @file test_binary_io.cpp
 * @author TV1 (Vy)
 * @brief Tests binary serialisation and string pool utilities
 */

#include "core/BinaryIO.h"

#ifdef NDEBUG
#undef NDEBUG
#endif

#include <cassert>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>

using namespace BinaryIO;

// Integer Serialisation Tests
void testIntegerSerialisation() {
    std::stringstream file;

    assert(writeUInt8(file, 255));
    assert(writeUInt32(file, 0x12345678));
    assert(writeInt32(file, -12345));
    assert(writeInt64(file, -1000000));

    assert(file.str().size() == 17);

    file.seekg(0);

    uint8_t a = 0;
    uint32_t b = 0;
    int32_t c = 0;
    int64_t d = 0;

    assert(readUInt8(file, a));
    assert(readUInt32(file, b));
    assert(readInt32(file, c));
    assert(readInt64(file, d));

    assert(a == 255);
    assert(b == 0x12345678);
    assert(c == -12345);
    assert(d == -1000000);
}

void testLittleEndianEncoding() {
    std::ostringstream file;

    assert(writeUInt32(file, 0x12345678));
    assert(writeInt32(file, -2));
    assert(writeInt64(file, -1));

    const std::string expected(
        "\x78\x56\x34\x12"
        "\xFE\xFF\xFF\xFF"
        "\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF",
        16
    );

    assert(file.str() == expected);
}

void testIntegerLimits() {
    std::stringstream file;

    const int32_t signed32Values[] = { std::numeric_limits<int32_t>::min(), -1, 0, 1, std::numeric_limits<int32_t>::max() };

    const int64_t signed64Values[] = { std::numeric_limits<int64_t>::min(), -1, 0, 1, std::numeric_limits<int64_t>::max() };

    for (int32_t value : signed32Values) {
        assert(writeInt32(file, value));
    }

    for (int64_t value : signed64Values) {
        assert(writeInt64(file, value));
    }

    assert(writeUInt32(file, std::numeric_limits<uint32_t>::max()));

    file.seekg(0);

    for (int32_t expected : signed32Values) {
        int32_t result = 0;
        assert(readInt32(file, result));
        assert(result == expected);
    }

    for (int64_t expected : signed64Values) {
        int64_t result = 0;
        assert(readInt64(file, result));
        assert(result == expected);
    }

    uint32_t result = 0;

    assert(readUInt32(file, result));
    assert(result == std::numeric_limits<uint32_t>::max());
}

void testFailedIntegerOperations() {
    std::istringstream empty("");
    std::istringstream truncated32("AB");
    std::istringstream truncatedSigned32("AB");
    std::istringstream truncated64("ABCD");

    uint8_t a = 10;
    uint32_t b = 20;
    int32_t c = -30;
    int64_t d = -40;

    assert(!readUInt8(empty, a));
    assert(!readUInt32(truncated32, b));
    assert(!readInt32(truncatedSigned32, c));
    assert(!readInt64(truncated64, d));

    assert(a == 10);
    assert(b == 20);
    assert(c == -30);
    assert(d == -40);

    std::ostringstream invalid;
    invalid.setstate(std::ios::failbit);

    assert(!writeUInt8(invalid, 1));
    assert(!writeUInt32(invalid, 1));
    assert(!writeInt32(invalid, -1));
    assert(!writeInt64(invalid, -1));
}

// Header Operation Tests
void testHeaderSerialization() {
    std::stringstream file;

    assert(writeHeader(file, WALLET_MAGIC, WALLET_RECORD_SIZE, 3, 4));

    assert(file.str() == std::string(
        "WALT\x02\x00\x00\x00"
        "\x1D\x00\x00\x00"
        "\x03\x00\x00\x00"
        "\x04\x00\x00\x00",
        20
    ));

    file.seekg(0);

    FileHeader header{};

    assert(readHeader(file, header));

    assert(std::string(header.magic, 4) == WALLET_MAGIC);
    assert(header.version == FORMAT_VERSION);
    assert(header.recordSize == WALLET_RECORD_SIZE);
    assert(header.recordCount == 3);
    assert(header.nextId == 4);
}

void testHeaderValidation() {
    FileHeader header{
        {'W', 'A', 'L', 'T'},
        FORMAT_VERSION,
        WALLET_RECORD_SIZE,
        3,
        4
    };

    assert(validateHeader(header, WALLET_MAGIC, 29, 107, 100));

    // Incorrect magic and record size
    assert(!validateHeader(header, INCOME_SOURCE_MAGIC, 29, 107, 100));
    assert(!validateHeader(header, WALLET_MAGIC, 13, 107, 100));

    // Incorrect file size
    assert(!validateHeader(header, WALLET_MAGIC, 29, 106, 100));
    assert(!validateHeader(header, WALLET_MAGIC, 29, 108, 100));

    // Record count exceeds limit
    assert(!validateHeader(header, WALLET_MAGIC, 29, 107, 2));

    // Unsupported version
    header.version = 1;
    assert(!validateHeader(header, WALLET_MAGIC, 29, 107, 100));
    header.version = FORMAT_VERSION;

    // Invalid next ID
    header.nextId = 0;
    assert(!validateHeader(header, WALLET_MAGIC, 29, 107, 100));

    header.nextId = -1;
    assert(!validateHeader(header, WALLET_MAGIC, 29, 107, 100));

    header.nextId = 3;
    assert(!validateHeader(header, WALLET_MAGIC, 29, 107, 100));

    // Deleted records may leave gaps between IDs
    header.nextId = 10;
    assert(validateHeader(header, WALLET_MAGIC, 29, 107, 100));

    // Empty dataset
    header.recordCount = 0;
    header.nextId = 1;

    assert(validateHeader(header, WALLET_MAGIC, 29, 20, 100));
    assert(!validateHeader(header, WALLET_MAGIC, 29, 0, 100));

    // Empty dataset after physical deletion
    header.nextId = 10;
    assert(validateHeader(header, WALLET_MAGIC, 29, 20, 100));

    // Exhausted ID state
    header.nextId = std::numeric_limits<int32_t>::max();
    assert(validateHeader(header, WALLET_MAGIC, 29, 20, 100));
}

void testFailedHeaderOperations() {
    std::ostringstream output;

    assert(!writeHeader(output, "BAD", WALLET_RECORD_SIZE, 3, 4));
    assert(!writeHeader(output, WALLET_MAGIC, 0, 3, 4));
    assert(!writeHeader(output, WALLET_MAGIC, WALLET_RECORD_SIZE, 3, 0));
    assert(!writeHeader(output, WALLET_MAGIC, WALLET_RECORD_SIZE, 3, -1));
    assert(!writeHeader(output, WALLET_MAGIC, WALLET_RECORD_SIZE, 3, 3));

    assert(output.str().empty());

    // Header missing the next ID field
    std::istringstream truncated(std::string(
        "WALT\x02\x00\x00\x00"
        "\x1D\x00\x00\x00"
        "\x03\x00\x00\x00",
        16
    ));

    FileHeader header{
        {'T', 'E', 'S', 'T'},
        7,
        99,
        5,
        6
    };

    assert(!readHeader(truncated, header));

    assert(std::string(header.magic, 4) == "TEST");
    assert(header.version == 7);
    assert(header.recordSize == 99);
    assert(header.recordCount == 5);
    assert(header.nextId == 6);
}

// File Operation Tests
void testFileSize() {
    std::istringstream file("Hello World");

    file.seekg(5);

    uint64_t size = 0;

    assert(getFileSize(file, size));
    assert(size == 11);
    assert(file.tellg() == std::streampos(5));

    std::istringstream empty("");

    assert(getFileSize(empty, size));
    assert(size == 0);

    std::istringstream invalid("ABC");
    invalid.setstate(std::ios::failbit);

    size = 999;

    assert(!getFileSize(invalid, size));
    assert(size == 999);
}

void testRecordPosition() {
    FileHeader header{
        {'W', 'A', 'L', 'T'},
        FORMAT_VERSION,
        WALLET_RECORD_SIZE,
        3,
        4
    };

    std::streamoff position = 0;

    assert(getRecordPosition(header, 0, position));
    assert(position == HEADER_SIZE);

    assert(getRecordPosition(header, 1, position));
    assert(position == HEADER_SIZE + WALLET_RECORD_SIZE);

    assert(getRecordPosition(header, 2, position));
    assert(position == HEADER_SIZE + 2 * WALLET_RECORD_SIZE);
}

void testInvalidRecordPosition() {
    FileHeader header{
        {'W', 'A', 'L', 'T'},
        FORMAT_VERSION,
        WALLET_RECORD_SIZE,
        3,
        4
    };

    std::streamoff position = 999;

    // Index out of range.
    assert(!getRecordPosition(header, 3, position));
    assert(position == 999);

    // Empty dataset.
    header.recordCount = 0;
    assert(!getRecordPosition(header, 0, position));

    // Invalid record size.
    header.recordCount = 3;
    header.recordSize = 0;
    assert(!getRecordPosition(header, 0, position));

    // Unsupported format version.
    header.recordSize = WALLET_RECORD_SIZE;
    header.version = 1;
    assert(!getRecordPosition(header, 0, position));

    assert(position == 999);
}

void testRandomAccessOperations() {
    std::stringstream file;

    constexpr uint32_t RECORD_SIZE = 4;

    assert(writeHeader(file, "TEST", RECORD_SIZE, 3, 4));

    assert(writeInt32(file, 100));
    assert(writeInt32(file, 200));
    assert(writeInt32(file, 300));

    file.seekg(0);

    FileHeader header{};
    assert(readHeader(file, header));

    // Read the third record directly.
    int32_t value = 0;

    assert(seekRecordForRead(file, header, 2));
    assert(readInt32(file, value));
    assert(value == 300);

    // Update the second record directly.
    assert(seekRecordForWrite(file, header, 1));
    assert(writeInt32(file, 999));

    // Verify that other records remain unchanged.
    assert(seekRecordForRead(file, header, 0));
    assert(readInt32(file, value));
    assert(value == 100);

    assert(readInt32(file, value));
    assert(value == 999);

    assert(readInt32(file, value));
    assert(value == 300);

    // Reject invalid indices.
    assert(!seekRecordForRead(file, header, 3));
    assert(!seekRecordForWrite(file, header, 3));

    // Verify that the file size remains unchanged.
    uint64_t fileSize = 0;

    assert(getFileSize(file, fileSize));
    assert(fileSize == HEADER_SIZE + 3 * RECORD_SIZE);
}

// String Pool Tests
void testStringPoolOperations() {
    std::stringstream pool;

    uint32_t offset = 0;
    uint32_t length = 0;

    assert(appendString(pool, "Cash", offset, length));
    assert(offset == 0 && length == 4);

    assert(appendString(pool, "Bank", offset, length));
    assert(offset == 4 && length == 4);

    // Appending must always write at the end.
    pool.seekp(0);

    assert(appendString(pool, "Savings", offset, length));
    assert(offset == 8 && length == 7);

    assert(pool.str() == "CashBankSavings");

    uint64_t poolSize = 0;
    assert(getFileSize(pool, poolSize));
    assert(poolSize == 15);

    std::string value;

    assert(readString(pool, 0, 4, poolSize, value));
    assert(value == "Cash");

    assert(readString(pool, 4, 4, poolSize, value));
    assert(value == "Bank");

    assert(readString(pool, 8, 7, poolSize, value));
    assert(value == "Savings");
}

void testEmptyAndUtf8Strings() {
    std::stringstream pool;

    uint32_t offset = 0;
    uint32_t length = 0;
    std::string value = "Old value";

    assert(appendString(pool, "", offset, length));
    assert(offset == 0 && length == 0);

    assert(readString(pool, offset, length, 0, value));
    assert(value.empty());

    const std::string name = u8"Ví";

    assert(appendString(pool, name, offset, length));
    assert(offset == 0 && length == 3);

    assert(readString(pool, offset, length, 3, value));
    assert(value == name);

    assert(appendString(pool, "", offset, length));
    assert(offset == 3 && length == 0);

    assert(readString(pool, offset, length, 3, value));
    assert(value.empty());
}

void testPoolReferenceValidation() {
    constexpr uint32_t MAX_POOL_SIZE = std::numeric_limits<uint32_t>::max();

    assert(isValidPoolReference(0, 0, 0));
    assert(isValidPoolReference(0, 4, 15));
    assert(isValidPoolReference(8, 7, 15));
    assert(isValidPoolReference(15, 0, 15));

    assert(!isValidPoolReference(16, 0, 15));
    assert(!isValidPoolReference(15, 1, 15));
    assert(!isValidPoolReference(8, 10, 15));

    assert(isValidPoolReference(MAX_POOL_SIZE, 0, MAX_POOL_SIZE));
    assert(!isValidPoolReference(MAX_POOL_SIZE, 1, MAX_POOL_SIZE));

    assert(!isValidPoolReference(0, 0, static_cast<uint64_t>(MAX_POOL_SIZE) + 1));
}

void testFailedStringOperations() {
    std::istringstream pool("CashBankSavings");

    std::string value = "Unchanged";

    assert(!readString(pool, 8, 100, 15, value));
    assert(value == "Unchanged");

    std::istringstream truncated("AB");

    assert(!readString(truncated, 0, 4, 4, value));
    assert(value == "Unchanged");

    std::ostringstream invalid;
    invalid.setstate(std::ios::failbit);

    uint32_t offset = 99;
    uint32_t length = 88;

    assert(!appendString(invalid, "Test", offset, length));
    assert(offset == 99);
    assert(length == 88);
}

int main() {
    testIntegerSerialisation();
    testLittleEndianEncoding();
    testIntegerLimits();
    testFailedIntegerOperations();

    testHeaderSerialization();
    testHeaderValidation();
    testFailedHeaderOperations();

    testFileSize();

    testRecordPosition();
    testInvalidRecordPosition();
    testRandomAccessOperations();

    testStringPoolOperations();
    testEmptyAndUtf8Strings();
    testPoolReferenceValidation();
    testFailedStringOperations();

    std::cout << "All 15 Binary I/O test groups passed!\n";

    return 0;
}
