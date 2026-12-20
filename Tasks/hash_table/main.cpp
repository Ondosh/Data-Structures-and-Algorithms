#include "HashTable.hpp"

#include <chrono>
#include <random>
#include <unordered_map>

#ifdef _WIN32
#include <windows.h>
#endif

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif

    int failed = 0;   // сколько проверок не прошло
    auto check = [&failed](const std::string& name, bool ok) {
        std::cout << "  " << name << ": " << (ok ? "да" : "НЕТ") << "\n";
        if (!ok) ++failed;
    };

    // =========== ТЕСТ 1: хеш-функция ===========
    std::cout << "=========== ТЕСТ 1: хеш-функция ===========\n\n";
    for (std::string s : {"pear", "grape", "kiwi", "abc", "cba"})
        std::cout << "  " << s << ": хеш " << hashFunction(s) << ", ячейка из 11: "
                  << hashFunction(s) % 11 << "\n";
    check("одинаковые строки дают одинаковый хеш",
          hashFunction(std::string("pear")) == hashFunction(std::string("pear")));
    check("порядок букв важен (abc и cba различаются)",
          hashFunction(std::string("abc")) != hashFunction(std::string("cba")));

    // =========== ТЕСТ 2: вставка, поиск, удаление по шагам ===========
    // pear, grape и lime попадают в одну ячейку 0 — это коллизия.
    std::cout << "\n=========== ТЕСТ 2: вставка, поиск, удаление ===========\n\n";
    HashTable<std::string, int> prices;
    prices.setTrace(true);
    prices.insert("pear", 50);
    prices.insert("kiwi", 90);
    prices.insert("grape", 80);
    prices.insert("lime", 70);
    prices.insert("plum", 40);
    prices.print();

    std::cout << "\n";
    int* found = prices.find("lime");
    check("нашли lime в конце цепочки, цена 70", found && *found == 70);
    check("banana нет в таблице", prices.find("banana") == nullptr);

    std::cout << "\n";
    bool isNew = prices.insert("pear", 55);
    check("повторный ключ не добавился, а обновил значение",
          !isNew && prices.size() == 5 && *prices.find("pear") == 55);

    std::cout << "\n";
    bool removed = prices.remove("grape");
    bool removedAgain = prices.remove("grape");
    prices.print();
    check("grape удалён из середины цепочки, соседи остались",
          removed && !removedAgain && prices.contains("pear") && prices.contains("lime") &&
              !prices.contains("grape") && prices.size() == 4);

    // =========== ТЕСТ 3: рост таблицы ===========
    // Девятый элемент превышает 75% от 11 ячеек.
    std::cout << "\n=========== ТЕСТ 3: рост таблицы ===========\n\n";
    prices.insert("grape", 80);
    prices.insert("apple", 30);
    prices.insert("mango", 99);
    prices.insert("cherry", 65);
    std::cout << "  элементов " << prices.size() << ", ячеек " << prices.capacity() << "\n";
    prices.insert("banana", 20);
    prices.print();
    bool allHere = true;
    for (std::string s : {"pear", "kiwi", "grape", "lime", "plum", "apple", "mango", "cherry", "banana"})
        allHere = allHere && prices.contains(s);
    check("таблица выросла до 23 ячеек, все 9 ключей на месте",
          prices.capacity() == 23 && prices.size() == 9 && allHere);

    // =========== ТЕСТ 4: 20000 случайных операций, сверка с std::unordered_map ===========
    std::cout << "\n=========== ТЕСТ 4: сверка с std::unordered_map ===========\n\n";
    std::mt19937 rng(42);
    HashTable<int, int> mine;
    std::unordered_map<int, int> standard;
    bool same = true;
    for (int i = 0; i < 20000; ++i) {
        int key = static_cast<int>(rng() % 2001) - 1000;   // и отрицательные тоже
        if (rng() % 2) {
            bool wasNew = standard.find(key) == standard.end();
            standard[key] = i;
            same = same && mine.insert(key, i) == wasNew;
        } else {
            same = same && mine.remove(key) == (standard.erase(key) > 0);
        }
        same = same && mine.size() == standard.size();
    }
    for (int key = -1000; key <= 1000; ++key) {
        int* value = mine.find(key);
        auto it = standard.find(key);
        same = same && (value ? it != standard.end() && it->second == *value : it == standard.end());
    }
    check("после 20000 операций содержимое совпадает", same);

    // =========== ТЕСТ 5: 15000 элементов с таймером ===========
    std::cout << "\n=========== ТЕСТ 5: 15000 элементов ===========\n\n";
    using Clock = std::chrono::steady_clock;
    auto ms = [](Clock::time_point from, Clock::time_point to) {
        return std::chrono::duration<double, std::milli>(to - from).count();
    };

    std::vector<std::string> keys;
    for (int i = 0; i < 15000; ++i) keys.push_back("key" + std::to_string(i));

    HashTable<std::string, int> big;
    auto t0 = Clock::now();
    for (int i = 0; i < 15000; ++i) big.insert(keys[i], i);
    auto t1 = Clock::now();

    bool allFound = true;
    for (int i = 0; i < 15000; ++i) {
        int* value = big.find(keys[i]);
        allFound = allFound && value && *value == i;
    }
    auto t2 = Clock::now();

    // Для сравнения: те же поиски перебором обычного массива
    size_t foundByScan = 0;
    for (const std::string& key : keys)
        for (const std::string& other : keys)
            if (key == other) { ++foundByScan; break; }
    auto t3 = Clock::now();

    std::cout << "  вставка 15000 ключей:            " << ms(t0, t1) << " мс\n";
    std::cout << "  поиск 15000 ключей в таблице:    " << ms(t1, t2) << " мс\n";
    std::cout << "  поиск 15000 ключей перебором:    " << ms(t2, t3) << " мс\n";
    std::cout << "  ячеек " << big.capacity() << ", заполненность " << big.loadFactor()
              << ", самая длинная цепочка " << big.longestChain() << "\n";
    check("все 15000 ключей найдены", allFound && foundByScan == 15000);
    check("цепочки короткие (не длиннее 10)", big.longestChain() <= 10);

    std::cout << "\nВсе проверки пройдены: " << (failed == 0 ? "да" : "НЕТ") << "\n";
    return failed;
}
