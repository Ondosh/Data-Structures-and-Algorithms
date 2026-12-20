#include "Dictionary.hpp"

#include <algorithm>
#include <chrono>
#include <map>
#include <random>
#include <sstream>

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

    // =========== ТЕСТ 1: англо-русский словарь ===========
    std::cout << "=========== ТЕСТ 1: добавление, поиск, удаление ===========\n\n";
    Dictionary<std::string, std::string> words{{"cat", "кошка"}, {"dog", "собака"}};
    words.add("house", "дом");
    words["tree"] = "дерево";
    std::cout << "  ";
    words.print();

    check("в словаре 4 слова", words.size() == 4);
    check("get(\"dog\") вернул \"собака\"", words.get("dog") == "собака");
    check("add не меняет слово, которое уже есть",
          !words.add("cat", "кот") && words.get("cat") == "кошка");
    words.set("cat", "кот");
    check("set заменяет значение", words.get("cat") == "кот" && words.size() == 4);
    check("remove удаляет слово", words.remove("house") && !words.contains("house"));
    check("повторный remove возвращает false", !words.remove("house") && words.size() == 3);

    // =========== ТЕСТ 2: ключа нет ===========
    std::cout << "\n=========== ТЕСТ 2: ключа нет в словаре ===========\n\n";
    bool thrown = false;
    try {
        words.get("sun");
    } catch (const std::out_of_range& error) {
        thrown = true;
        std::cout << "  get(\"sun\"): " << error.what() << "\n";
    }
    check("get бросает исключение", thrown);
    check("getOr возвращает запасное значение", words.getOr("sun", "?") == "?");
    check("get и getOr не добавили ключ", !words.contains("sun"));
    check("скобки [] создают ключ с пустым значением",
          words["sun"].empty() && words.contains("sun") && words.size() == 4);

    // =========== ТЕСТ 3: коллекции и подсчёт слов ===========
    std::cout << "\n=========== ТЕСТ 3: подсчёт слов и коллекции ===========\n\n";
    Dictionary<std::string, int> count;
    std::stringstream text("the cat and the dog and the bird");
    std::string word;
    while (text >> word) ++count[word];   // нового слова нет -> создаётся с 0
    std::cout << "  ";
    count.print();
    check("the встретилось 3 раза, cat 1 раз", count.get("the") == 3 && count.get("cat") == 1);

    // Порядок ключей в хеш-таблице не определён, поэтому для вывода сортируем
    std::vector<std::string> keys = count.keys();
    std::sort(keys.begin(), keys.end());
    std::cout << "  ключи по алфавиту:";
    for (const std::string& key : keys) std::cout << " " << key;
    std::cout << "\n";
    check("keys() содержит все 5 слов",
          keys == std::vector<std::string>({"and", "bird", "cat", "dog", "the"}));

    int total = 0;
    for (int value : count.values()) total += value;
    check("сумма values() равна числу слов в тексте (8)", total == 8);

    bool pairsMatch = count.items().size() == 5;
    for (const std::pair<std::string, int>& pair : count.items())
        pairsMatch = pairsMatch && count.get(pair.first) == pair.second;
    check("items() содержит правильные пары", pairsMatch);

    // =========== ТЕСТ 4: копирование и очистка ===========
    std::cout << "\n=========== ТЕСТ 4: копирование и очистка ===========\n\n";
    Dictionary<std::string, int> copy = count;
    copy["cat"] = 100;
    check("копия не зависит от оригинала", copy.get("cat") == 100 && count.get("cat") == 1);
    copy.clear();
    check("clear очищает словарь", copy.empty() && copy.keys().empty() && count.size() == 5);
    copy["new"] = 1;
    check("после clear словарём можно пользоваться", copy.size() == 1 && copy.get("new") == 1);

    // =========== ТЕСТ 5: 20000 случайных операций, сверка с std::map ===========
    std::cout << "\n=========== ТЕСТ 5: сверка с std::map ===========\n\n";
    std::mt19937 rng(42);
    Dictionary<int, int> mine;
    std::map<int, int> standard;
    bool same = true;
    for (int i = 0; i < 20000; ++i) {
        int key = static_cast<int>(rng() % 2001) - 1000;
        switch (rng() % 4) {
            case 0: same = same && mine.add(key, i) == standard.insert({key, i}).second; break;
            case 1: mine.set(key, i); standard[key] = i; break;
            case 2: mine[key] += i; standard[key] += i; break;
            default: same = same && mine.remove(key) == (standard.erase(key) > 0);
        }
        same = same && mine.size() == standard.size();
    }
    std::vector<std::pair<int, int>> items = mine.items();
    std::sort(items.begin(), items.end());
    same = same && items == std::vector<std::pair<int, int>>(standard.begin(), standard.end());
    check("после 20000 операций содержимое совпадает", same);

    // =========== ТЕСТ 6: 15000 элементов с таймером ===========
    std::cout << "\n=========== ТЕСТ 6: 15000 элементов ===========\n\n";
    using Clock = std::chrono::steady_clock;
    auto ms = [](Clock::time_point from, Clock::time_point to) {
        return std::chrono::duration<double, std::milli>(to - from).count();
    };
    Dictionary<std::string, int> big;
    auto t0 = Clock::now();
    for (int i = 0; i < 15000; ++i) big.add("key" + std::to_string(i), i);
    auto t1 = Clock::now();
    bool allFound = big.size() == 15000;
    for (int i = 0; i < 15000; ++i) allFound = allFound && big.getOr("key" + std::to_string(i), -1) == i;
    auto t2 = Clock::now();
    std::cout << "  добавление: " << ms(t0, t1) << " мс, поиск: " << ms(t1, t2) << " мс\n";
    check("все 15000 ключей найдены", allFound);

    std::cout << "\nВсе проверки пройдены: " << (failed == 0 ? "да" : "НЕТ") << "\n";
    return failed;
}
