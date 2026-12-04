/**
 * @file IncomeSource.cpp
 * @author TV2
 * @brief IncomeSource model implementation
 */
#include "models/IncomeSource.h"

IncomeSource::IncomeSource() : m_id(INVALID_ID), m_name(""), m_isDeleted(false) {}
IncomeSource::IncomeSource(int id, const std::string& name, bool isDeleted) : m_id(id), m_name(name), m_isDeleted(isDeleted) {}

int IncomeSource::getId() const { return m_id; }
const std::string& IncomeSource::getName() const { return m_name; }
bool IncomeSource::isDeleted() const { return m_isDeleted; }
bool IncomeSource::isValid() const { return (m_id > INVALID_ID) && (!m_isDeleted) && (!m_name.empty()); }

bool IncomeSource::setName(const std::string& name) { if (name.empty()) return false; m_name = name; return true; }
void IncomeSource::setDeleted(bool deleted) { m_isDeleted = deleted; }
