#pragma once

#include <utility>
#include <vector>

// Контейнер из ЛР 3.1. Передача по значению позволяет хранить и unique_ptr.
template <class T> class MyStorage {
  public:
    using Index = typename std::vector<T>::size_type;
    auto begin() { return m_items.begin(); }
    auto end() { return m_items.end(); }
    auto begin() const { return m_items.begin(); }
    auto end() const { return m_items.end(); }

    Index getCount() const { return m_items.size(); }
    T &getObject(Index index) { return m_items.at(index); }
    const T &getObject(Index index) const { return m_items.at(index); }

    void add(T object) { m_items.push_back(std::move(object)); }

    void remove(Index index) {
        if (index < getCount())
            m_items.erase(m_items.begin() + index);
    }

  private:
    std::vector<T> m_items;
};
