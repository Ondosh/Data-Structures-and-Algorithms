#pragma once

#include <iostream>
#include <list>
#include <string>
#include <utility>
#include <vector>

// =========================================================================
// ХЕШ-ТАБЛИЦА НА СПИСКАХ (метод цепочек)
// =========================================================================
//
// Хранит пары "ключ -> значение" и находит их в среднем за O(1):
// не ищет ключ перебором, а сразу ВЫЧИСЛЯЕТ, в какой ячейке он лежит.
//
//   1) хеш-функция превращает ключ в большое число:  "kiwi" -> 3292336
//   2) остаток от деления на число ячеек — номер:    3292336 % 11 = 3
//
// Ключей бывает больше, чем ячеек, поэтому разные ключи могут попасть
// в одну ячейку. Это КОЛЛИЗИЯ. Поэтому в ячейке лежит не один элемент,
// а список (цепочка):
//
//   [0] pear:50 -> grape:80 -> lime:70
//   [1] -
//   [2] -
//   [3] kiwi:90
//
// Чтобы цепочки оставались короткими, таблица растёт, когда заполнена
// больше чем на 75%.
//
// Вставка, поиск, удаление: в среднем O(1). В худшем случае O(n) — если
// все ключи попали в одну ячейку.
//
// setTrace(true) печатает каждый шаг.

// =========================================================================
// ХЕШ-ФУНКЦИЯ
// =========================================================================
// Требования: одинаковые ключи всегда дают одинаковый хеш, а разные ключи
// по возможности разбросаны по ячейкам равномерно.

// Строка. Берём символы по очереди: хеш умножаем на 31 и прибавляем код
// символа. Для "abc" это a*31*31 + b*31 + c.
// Умножение нужно, чтобы порядок букв влиял на результат: если просто
// сложить коды, у "abc" и "cba" хеш был бы одинаковым.
// На длинных строках число переполняется — для беззнакового типа это
// разрешено, лишние старшие разряды просто отбрасываются.
inline size_t hashFunction(const std::string& key) {
    size_t hash = 0;
    for (unsigned char symbol : key) hash = hash * 31 + symbol;
    return hash;
}

// Целое число — само себе хеш. Беззнаковый тип нужен, чтобы остаток
// от деления отрицательного ключа не получился отрицательным.
inline size_t hashFunction(int key) {
    return static_cast<unsigned int>(key);
}

// =========================================================================
// ТАБЛИЦА
// =========================================================================
template <typename K, typename V>
class HashTable {
private:
    struct Entry {
        K key;
        V value;
    };
    using Chain = std::list<Entry>;

    std::vector<Chain> buckets_;   // ячейки, в каждой — цепочка
    size_t size_;                  // количество элементов
    bool trace_;                   // печатать ли шаги

    // Номер ячейки для ключа
    size_t indexOf(const K& key) const {
        return hashFunction(key) % buckets_.size();
    }

    // ---------------------------------------------------------------
    // РОСТ ТАБЛИЦЫ
    // ---------------------------------------------------------------
    // Номер ячейки зависит от числа ячеек (остаток от деления), поэтому
    // каждый элемент нужно разложить заново.
    // Размеры 11, 23, 47, 95... нечётные: при чётном числе ячеек (особенно
    // степени двойки) остаток зависит от хеша хуже, и коллизий больше.
    void grow() {
        std::vector<Chain> old(buckets_.size() * 2 + 1);
        old.swap(buckets_);   // теперь buckets_ — новые пустые ячейки
        if (trace_)
            std::cout << "  таблица заполнена больше чем на 75% -> растёт: было ячеек "
                      << old.size() << ", стало " << buckets_.size() << "\n";

        // splice переносит сам узел списка, а не копирует его. Поэтому
        // указатели, которые вернул find, после роста остаются верными.
        for (Chain& chain : old) {
            while (!chain.empty()) {
                Chain& target = buckets_[indexOf(chain.front().key)];
                target.splice(target.end(), chain, chain.begin());
            }
        }
    }

public:
    HashTable() : buckets_(11), size_(0), trace_(false) {}

    size_t size() const { return size_; }
    bool empty() const { return size_ == 0; }
    size_t capacity() const { return buckets_.size(); }   // число ячеек

    // Заполненность: сколько элементов в среднем приходится на ячейку
    double loadFactor() const { return static_cast<double>(size_) / buckets_.size(); }

    // Длина самой длинной цепочки — показывает качество хеш-функции
    size_t longestChain() const {
        size_t longest = 0;
        for (const Chain& chain : buckets_)
            if (chain.size() > longest) longest = chain.size();
        return longest;
    }

    void setTrace(bool on) { trace_ = on; }

    // ---------------------------------------------------------------
    // ПОИСК. Указатель на значение или nullptr, если ключа нет.
    // ---------------------------------------------------------------
    // Вычисляем ячейку и просматриваем только её цепочку.
    // Ключи сравниваем обязательно: в цепочке лежат и чужие ключи.
    V* find(const K& key) {
        for (Entry& entry : buckets_[indexOf(key)])
            if (entry.key == key) return &entry.value;
        return nullptr;
    }

    // То же для таблицы, которую нельзя менять (const)
    const V* find(const K& key) const {
        for (const Entry& entry : buckets_[indexOf(key)])
            if (entry.key == key) return &entry.value;
        return nullptr;
    }

    // Все пары "ключ, значение" одним массивом. Порядок — как в ячейках,
    // то есть не по алфавиту и не по времени добавления.
    std::vector<std::pair<K, V>> entries() const {
        std::vector<std::pair<K, V>> result;
        for (const Chain& chain : buckets_)
            for (const Entry& entry : chain) result.push_back({entry.key, entry.value});
        return result;
    }

    bool contains(const K& key) const {
        for (const Entry& entry : buckets_[indexOf(key)])
            if (entry.key == key) return true;
        return false;
    }

    // ---------------------------------------------------------------
    // ВСТАВКА. true — ключ новый, false — был, значение обновлено.
    // ---------------------------------------------------------------
    bool insert(const K& key, const V& value) {
        if (V* existing = find(key)) {
            *existing = value;
            if (trace_) std::cout << "  " << key << " уже есть -> новое значение " << value << "\n";
            return false;
        }

        // Станет больше 75%? Растём до вставки
        if ((size_ + 1) * 4 > buckets_.size() * 3) grow();

        Chain& chain = buckets_[indexOf(key)];
        if (trace_)
            std::cout << "  вставка " << key << ": хеш " << hashFunction(key) << " % "
                      << buckets_.size() << " = ячейка " << indexOf(key)
                      << (chain.empty() ? "" : ", там уже занято (коллизия) -> в конец цепочки")
                      << "\n";
        chain.push_back({key, value});
        ++size_;
        return true;
    }

    // ---------------------------------------------------------------
    // УДАЛЕНИЕ. false — такого ключа нет.
    // ---------------------------------------------------------------
    bool remove(const K& key) {
        Chain& chain = buckets_[indexOf(key)];
        for (auto it = chain.begin(); it != chain.end(); ++it) {
            if (it->key == key) {
                if (trace_)
                    std::cout << "  удаление " << key << " из ячейки " << indexOf(key) << "\n";
                chain.erase(it);   // соседи в списке сами соединятся
                --size_;
                return true;
            }
        }
        if (trace_) std::cout << "  " << key << " нет в таблице\n";
        return false;
    }

    // Печать всех ячеек:  [0] pear:50 -> lime:70
    void print() const {
        for (size_t i = 0; i < buckets_.size(); ++i) {
            std::cout << "    [" << i << "] ";
            if (buckets_[i].empty()) std::cout << "-";
            bool first = true;
            for (const Entry& entry : buckets_[i]) {
                if (!first) std::cout << " -> ";
                std::cout << entry.key << ":" << entry.value;
                first = false;
            }
            std::cout << "\n";
        }
    }
};
