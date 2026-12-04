/**
 * @file DynamicArray.h
 * @author TV1 (Mocked for TV2)
 * @brief Custom Dynamic Array implementation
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
        for (int i = 0; i < m_size; ++i) newData[i] = m_data[i];
        delete[] m_data;
        m_data = newData;
        m_capacity = newCapacity;
    }

public:
    DynamicArray() : m_size(0), m_capacity(10) { m_data = new T[m_capacity]; }
    ~DynamicArray() { delete[] m_data; }

    DynamicArray(const DynamicArray& other) : m_size(other.m_size), m_capacity(other.m_capacity) {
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

    void pushBack(const T& element) {
        if (m_size == m_capacity) reallocate(m_capacity * 2);
        m_data[m_size++] = element;
    }
    
    // COMPATIBILITY
    void add(const T& element) { pushBack(element); }
    void remove(int index) {
        if (index < 0 || index >= m_size) return;
        for (int i = index; i < m_size - 1; ++i) {
            m_data[i] = m_data[i + 1];
        }
        m_size--;
    }
    int size() const { return m_size; }
    bool empty() const { return m_size == 0; }

    void clear() { m_size = 0; }
    int getSize() const { return m_size; }
    T& operator[](int index) { return m_data[index]; }
    const T& operator[](int index) const { return m_data[index]; }
};

#endif
