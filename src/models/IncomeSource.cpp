/**
 * @file IncomeSource.cpp
 * @author TV2
 * @brief Implements IncomeSource model operations
 */
#include "models/IncomeSource.h"

namespace {
    bool isBlankName(const std::string& name) {
        return name.find_first_not_of(" \t\r\n") == std::string::npos;
    }
}

IncomeSource::IncomeSource()
    : m_id(INVALID_ID),
      m_name(""),
      m_isDeleted(false) {}

IncomeSource::IncomeSource(int id, const std::string& name, bool isDeleted)
    : m_id(id),
      m_name(name),
      m_isDeleted(isDeleted) {}

int IncomeSource::getId() const {
    return m_id;
}

const std::string& IncomeSource::getName() const {
    return m_name;
}

bool IncomeSource::isDeleted() const {
    return m_isDeleted;
}

bool IncomeSource::isValid() const {
    return (m_id > INVALID_ID) && (!m_isDeleted) && (!isBlankName(m_name));
}

bool IncomeSource::setName(const std::string& name) {
    if (isBlankName(name)) {
        return false;
    }
    m_name = name;
    return true;
}

void IncomeSource::setDeleted(bool deleted) {
    m_isDeleted = deleted;
}
