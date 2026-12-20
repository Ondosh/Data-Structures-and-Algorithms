#include "BracketsTree.hpp"

#include <ctime>
#include <random>

#ifdef _WIN32
#include <windows.h>
#endif

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif

    // =========== ТЕСТ 1: пример из условия, по шагам ===========
    std::cout << "=========== ТЕСТ 1: (()()) 3,4,2 ===========\n\n";
    BracketsTree a("(()())", "3,4,2", true);
    std::cout << "\nДерево:\n";
    a.print();

    // =========== ТЕСТ 2: случайная начальная точка обхода ===========
    // Обходим дерево из случайного узла, получаем новые две строки
    // и восстанавливаем дерево по ним. Корень может оказаться другим,
    // но связи между узлами должны совпасть.
    std::cout << "\n=========== ТЕСТ 2: случайная начальная точка ===========\n\n";
    BracketsTree b("(()(()())())", "1,5,3,7,8,6");
    std::cout << "Исходное дерево:\n";
    b.print();

    std::mt19937 rng(static_cast<unsigned>(std::time(nullptr)));
    BracketsTree::Record record = b.traverseFrom(rng() % b.size());
    std::cout << "\nОбход из случайного узла: " << record.brackets << " " << record.numbers << "\n";

    BracketsTree c(record.brackets, record.numbers);
    std::cout << "Восстановленное дерево:\n";
    c.print();
    std::cout << "\nСвязи между узлами совпадают: " << (b.edges() == c.edges() ? "да" : "НЕТ") << "\n";

    // =========== ТЕСТ 3: неправильные строки ===========
    std::cout << "\n=========== ТЕСТ 3: ошибки во входных данных ===========\n\n";
    const BracketsTree::Record wrong[] = {
        {"(()", "1,2"}, {"())", "1"}, {"()()", "1,2"}, {"(()())", "3,4"}, {"(())", "1,x"}};
    for (const BracketsTree::Record& r : wrong) {
        std::cout << "  " << r.brackets << " " << r.numbers << " -> ";
        try {
            BracketsTree bad(r.brackets, r.numbers);
            std::cout << "ошибка не найдена\n";
        } catch (const std::invalid_argument& error) {
            std::cout << error.what() << "\n";
        }
    }
    return 0;
}
