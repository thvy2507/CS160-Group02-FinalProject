/**
 * @file IncomeSourceManager.h
 * @author TV2
 * @brief Manages income sources, historical lookup, and V2 binary persistence
 */
#ifndef MANAGERS_INCOME_SOURCE_MANAGER_H
#define MANAGERS_INCOME_SOURCE_MANAGER_H

#include <string>

#include "core/DynamicArray.h"
#include "models/IncomeSource.h"

class IncomeSourceManager {
public:
    IncomeSourceManager();
    ~IncomeSourceManager() = default;

    // RAM-only CRUD operations
    int addIncomeSource(const std::string& name);
    bool editIncomeSource(int sourceId, const std::string& newName);
    bool deleteIncomeSource(int sourceId);
    void viewAllIncomeSources() const;

    // Search and active/historical access
    bool exists(int sourceId) const;
    int findIndexById(int sourceId) const;
    int findIndexByName(const std::string& name) const;
    IncomeSource* getIncomeSourceById(int sourceId);
    const IncomeSource* getIncomeSourceById(int sourceId) const;
    std::string getIncomeSourceName(int sourceId) const;
    const IncomeSource* getStoredIncomeSourceById(int sourceId) const;

    const DynamicArray<IncomeSource>& getAllIncomeSources() const;
    int getActiveCount() const;

    // Binary Format V2 snapshot persistence (20-byte header + persistent nextId)
    bool loadFromBinary(const std::string& recordFilePath, const std::string& namePoolPath);
    bool saveToBinary(const std::string& recordFilePath, const std::string& namePoolPath) const;

    // Random-access in-place Rename/Delete using seekg()/seekp() via shared BinaryIO
    bool renameIncomeSourceInBinary(int sourceId, const std::string& newName,
                                    const std::string& recordFilePath, const std::string& namePoolPath);
    bool deleteIncomeSourceInBinary(int sourceId, const std::string& recordFilePath);

private:
    DynamicArray<IncomeSource> m_sources;
    int m_nextId;
};

#endif
