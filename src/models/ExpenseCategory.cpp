/**
 * @file ExpenseCategory.cpp
 * @author TV2
 * @brief Implements ExpenseCategory model operations
 */
#include "models/ExpenseCategory.h"

namespace {
    bool isBlankName(const std::string& name) {
        return name.find_first_not_of(" \t\r\n") == std::string::npos;
    }
}

ExpenseCategory::ExpenseCategory()
    : m_id(INVALID_ID),
      m_name(""),
      m_isDeleted(false) {}

ExpenseCategory::ExpenseCategory(int id, const std::string& name, bool isDeleted)
    : m_id(id),
      m_name(name),
      m_isDeleted(isDeleted) {}

int ExpenseCategory::getId() const {
    return m_id;
}

const std::string& ExpenseCategory::getName() const {
    return m_name;
}

bool ExpenseCategory::isDeleted() const {
    return m_isDeleted;
}

bool ExpenseCategory::isValid() const {
    return (m_id > INVALID_ID) && (!m_isDeleted) && (!isBlankName(m_name));
}

bool ExpenseCategory::setName(const std::string& name) {
    if (isBlankName(name)) {
        return false;
    }
    m_name = name;
    return true;
}

void ExpenseCategory::setDeleted(bool deleted) {
    m_isDeleted = deleted;
}
