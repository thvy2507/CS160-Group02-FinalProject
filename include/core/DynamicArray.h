/**
 * @file DynamicArray.h
 * @author TV1
 * @brief Custom dynamic array template
 */
#ifndef CORE_DYNAMIC_ARRAY_H
#define CORE_DYNAMIC_ARRAY_H

template <typename T>
class DynamicArray {
private:
    T* m_data;
    int m_size;
    int m_capacity;

    void reallocate(int newCapacity) {
        T* newData = new T[newCapacity];
        for (int i = 0; i < m_size; ++i) {
            newData[i] = m_data[i];
        }
        delete[] m_data;
        m_data = newData;
        m_capacity = newCapacity;
    }

public:
    DynamicArray() : m_data(nullptr), m_size(0), m_capacity(10) {
        m_data = new T[m_capacity];
    }

    ~DynamicArray() {
        delete[] m_data;
    }

    DynamicArray(const DynamicArray& other)
        : m_data(nullptr), m_size(other.m_size), m_capacity(other.m_capacity) {
        m_data = new T[m_capacity];
        for (int i = 0; i < m_size; ++i) {
            m_data[i] = other.m_data[i];
        }
    }

    DynamicArray& operator=(const DynamicArray& other) {
        if (this != &other) {
            delete[] m_data;
            m_size = other.m_size;
            m_capacity = other.m_capacity;
            m_data = new T[m_capacity];
            for (int i = 0; i < m_size; ++i) {
                m_data[i] = other.m_data[i];
            }
        }
        return *this;
    }

    void add(const T& element) {
        if (m_size == m_capacity) {
            reallocate(m_capacity * 2);
        }
        m_data[m_size++] = element;
    }

    void clear() {
        m_size = 0;
    }

    int getSize() const {
        return m_size;
    }

    T& operator[](int index) {
        return m_data[index];
    }

    const T& operator[](int index) const {
        return m_data[index];
    }
};

#endif
