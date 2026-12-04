/**
 * @file ExpenseCategory.h
 * @author TV2
 * @brief ExpenseCategory model definition
 */
#ifndef MODELS_EXPENSE_CATEGORY_H
#define MODELS_EXPENSE_CATEGORY_H

#include <cstdint>
#include <string>

class ExpenseCategory {
public:
    static constexpr int INVALID_ID = 0;
    ExpenseCategory();
    ExpenseCategory(int id, const std::string& name, bool isDeleted = false);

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
