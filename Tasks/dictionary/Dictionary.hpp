#pragma once

#include "../hash_table/HashTable.hpp"

#include <initializer_list>
#include <iostream>
#include <stdexcept>
#include <utility>
#include <vector>

// =========================================================================
// СЛОВАРЬ НА ОСНОВЕ ХЕШ-ТАБЛИЦЫ
// =========================================================================
//
// Словарь хранит пары "ключ -> значение", ключи не повторяются:
//
//   {cat: кошка, dog: собака}
//
// Чем словарь отличается от хеш-таблицы:
//   * хеш-таблица — это УСТРОЙСТВО: ячейки, хеши, коллизии, рост;
//   * словарь — это УДОБНЫЙ КЛАСС для пользователя: "дай значение по ключу",
//     "дай все ключи". Про ячейки он ничего не говорит.
//
// Словарь не наследует таблицу, а хранит её внутри себя (композиция).
// Снаружи таблица не видна, поэтому её можно заменить, например, деревом,
// и программы, которые пользуются словарём, менять не придётся.
//
// Коллекции:
//   * внутри таблицы ячейки — это std::vector, цепочки — std::list;
//   * keys(), values() и items() возвращают содержимое словаря как
//     std::vector, который можно перебрать циклом или отсортировать.
//
// Добавление, поиск и удаление — в среднем O(1), keys/values/items — O(n).
//
// Ключ: std::string или int (для них есть hashFunction).

template <typename K, typename V>
class Dictionary {
private:
    HashTable<K, V> table_;

public:
    // ---------------------------------------------------------------
    // КОНСТРУКТОРЫ
    // ---------------------------------------------------------------
    // Dictionary<std::string, int> a;                         — пустой
    // Dictionary<std::string, int> b{{"cat", 1}, {"dog", 2}}; — с парами
    Dictionary() {}

    Dictionary(std::initializer_list<std::pair<K, V>> pairs) {
        for (const std::pair<K, V>& pair : pairs) set(pair.first, pair.second);
    }

    size_t size() const { return table_.size(); }
    bool empty() const { return table_.empty(); }

    // ---------------------------------------------------------------
    // ДОБАВЛЕНИЕ И ИЗМЕНЕНИЕ
    // ---------------------------------------------------------------

    // Только добавляет. Если ключ уже есть — ничего не меняет, вернёт false.
    bool add(const K& key, const V& value) {
        if (table_.contains(key)) return false;
        table_.insert(key, value);
        return true;
    }

    // Записывает в любом случае: нового ключа нет — добавит, есть — заменит
    void set(const K& key, const V& value) {
        table_.insert(key, value);
    }

    // Доступ через скобки:  d["cat"] = "кошка";   d["cat"]
    // Если ключа нет, он создаётся со значением по умолчанию
    // (0 для int, "" для строки). Так же работает std::map.
    V& operator[](const K& key) {
        if (!table_.contains(key)) table_.insert(key, V());
        return *table_.find(key);
    }

    // ---------------------------------------------------------------
    // ПОИСК
    // ---------------------------------------------------------------
    bool contains(const K& key) const { return table_.contains(key); }

    // Значение по ключу. Ключа нет — исключение, словарь не меняется.
    const V& get(const K& key) const {
        const V* value = table_.find(key);
        if (!value) throw std::out_of_range("такого ключа в словаре нет");
        return *value;
    }

    // Значение по ключу или запасное значение, если ключа нет
    V getOr(const K& key, const V& defaultValue) const {
        const V* value = table_.find(key);
        return value ? *value : defaultValue;
    }

    // ---------------------------------------------------------------
    // УДАЛЕНИЕ
    // ---------------------------------------------------------------
    bool remove(const K& key) { return table_.remove(key); }   // false — ключа не было

    void clear() { table_ = HashTable<K, V>(); }   // заменяем таблицу пустой

    // ---------------------------------------------------------------
    // КОЛЛЕКЦИИ. Порядок элементов не определён, но у keys(), values()
    // и items() он одинаковый: keys()[i] соответствует values()[i].
    // ---------------------------------------------------------------
    std::vector<std::pair<K, V>> items() const { return table_.entries(); }

    std::vector<K> keys() const {
        std::vector<K> result;
        for (const std::pair<K, V>& pair : items()) result.push_back(pair.first);
        return result;
    }

    std::vector<V> values() const {
        std::vector<V> result;
        for (const std::pair<K, V>& pair : items()) result.push_back(pair.second);
        return result;
    }

    // {cat: кошка, dog: собака}
    void print() const {
        std::cout << "{";
        bool first = true;
        for (const std::pair<K, V>& pair : items()) {
            if (!first) std::cout << ", ";
            std::cout << pair.first << ": " << pair.second;
            first = false;
        }
        std::cout << "}\n";
    }
};
