/**
 * @file ExpenseCategory.cpp
 * @author TV2
 * @brief ExpenseCategory model implementation
 */
#include "models/ExpenseCategory.h"

ExpenseCategory::ExpenseCategory() : m_id(INVALID_ID), m_name(""), m_isDeleted(false) {}
ExpenseCategory::ExpenseCategory(int id, const std::string& name, bool isDeleted) : m_id(id), m_name(name), m_isDeleted(isDeleted) {}

int ExpenseCategory::getId() const { return m_id; }
const std::string& ExpenseCategory::getName() const { return m_name; }
bool ExpenseCategory::isDeleted() const { return m_isDeleted; }
bool ExpenseCategory::isValid() const { return (m_id > INVALID_ID) && (!m_isDeleted) && (!m_name.empty()); }

bool ExpenseCategory::setName(const std::string& name) { if (name.empty()) return false; m_name = name; return true; }
void ExpenseCategory::setDeleted(bool deleted) { m_isDeleted = deleted; }
