/**
 * @file IncomeSourceManager.h
 * @author TV2
 * @brief Manages income sources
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

    int addIncomeSource(const std::string& name, const std::string& recordPath = "", const std::string& poolPath = "");
    bool editIncomeSource(int sourceId, const std::string& newName, const std::string& recordPath = "", const std::string& poolPath = "");
    bool deleteIncomeSource(int sourceId, const std::string& recordPath = "");
    void viewAllIncomeSources() const;

    bool exists(int sourceId) const;
    int findIndexById(int sourceId) const;
    int findIndexByName(const std::string& name) const;
    IncomeSource* getIncomeSourceById(int sourceId);
    const IncomeSource* getIncomeSourceById(int sourceId) const;
    std::string getIncomeSourceName(int sourceId) const;
    const DynamicArray<IncomeSource>& getAllIncomeSources() const;
    int getActiveCount() const;

    bool loadFromBinary(const std::string& recordFilePath, const std::string& namePoolPath);
    bool saveToBinary(const std::string& recordFilePath, const std::string& namePoolPath) const;

private:
    bool updateRecordInFile(int index, const std::string& recordPath) const;
    DynamicArray<IncomeSource> m_sources;
    int m_nextId;
};

#endif
