/**
 * @file IncomeSource.h
 * @author TV2
 * @brief IncomeSource model definition
 */
#ifndef MODELS_INCOME_SOURCE_H
#define MODELS_INCOME_SOURCE_H

#include <cstdint>
#include <string>

class IncomeSource {
public:
    static constexpr int INVALID_ID = 0;
    IncomeSource();
    IncomeSource(int id, const std::string& name, bool isDeleted = false);

    int getId() const;
    const std::string& getName() const;
    bool isDeleted() const;
    bool isValid() const;

    bool setName(const std::string& name);
    void setDeleted(bool deleted);

private:
    int m_id;
    std::string m_name;
    bool m_isDeleted;
};

#endif
