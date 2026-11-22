#include "AVLTree.hpp"
#include <string>
#include <set>
#include <random>
#include <chrono>
#include <cmath>     // std::log2
#include <iomanip>   // std::setprecision
#include <sstream>   // std::ostringstream

#ifdef _WIN32
#include <windows.h>
#endif

// ==================== ПРОВЕРКА РАБОТЫ ====================

void check(const std::string& name, bool ok) {
    std::cout << (ok ? "  OK      " : "  ОШИБКА  ") << name << "\n";
}

void check(const std::string& name,
           const std::vector<int>& actual,
           const std::vector<int>& expected) {
    std::cout << (actual == expected ? "  OK      " : "  ОШИБКА  ") << name << ": ";
    for (int v : actual) std::cout << v << " ";
    if (actual != expected) {
        std::cout << "  (ожидали: ";
        for (int v : expected) std::cout << v << " ";
        std::cout << ")";
    }
    std::cout << "\n";
}

// ---------------- Четыре случая поворотов ----------------
/*
   В каждом случае вставляем три числа так, чтобы получился перевес,
   и проверяем, что дерево стало   2
                                  / \
                                 1   3
   Форму видно по прямому обходу: 2 1 3.
*/
void testRotationCase(const std::string& name, std::vector<int> values) {
    std::cout << name << ":\n";
    AVLTree<int> tree;
    tree.setTrace(true);
    for (int v : values) tree.insert(v);
    tree.print();
    check("прямой обход (форма)", tree.preOrder(), {2, 1, 3});
    check("дерево корректно (BST + AVL + высоты)", tree.isValid());
    std::cout << "\n";
}

void testRotations() {
    std::cout << "=========== ПОВОРОТЫ: 4 СЛУЧАЯ ===========\n";
    std::cout << "(при печати корень слева, в скобках — баланс узла)\n\n";
    testRotationCase("LL: 3, 2, 1 -> малый правый поворот", {3, 2, 1});
    testRotationCase("RR: 1, 2, 3 -> малый левый поворот", {1, 2, 3});
    testRotationCase("LR: 3, 1, 2 -> большой правый (малый левый вокруг 1, малый правый вокруг 3)",
                     {3, 1, 2});
    testRotationCase("RL: 1, 3, 2 -> большой левый (малый правый вокруг 3, малый левый вокруг 1)",
                     {1, 3, 2});
}

// ---------------- Вставка ----------------
void testInsert() {
    std::cout << "=========== ВСТАВКА ===========\n\n";

    /*
       В обычном BST вставка 1..7 по порядку дала бы цепочку высотой 7.
       AVL после поворотов получает идеальное дерево высотой 3:
               4
             /   \
            2     6
           / \   / \
          1   3 5   7
    */
    std::cout << "Вставляем 1..7 по порядку (с печатью поворотов):\n";
    AVLTree<int> tree;
    tree.setTrace(true);
    for (int v = 1; v <= 7; ++v) tree.insert(v);
    tree.setTrace(false);
    std::cout << "\n";
    tree.print();
    std::cout << "\n";

    check("симметричный обход отсортирован", tree.inOrder(), {1, 2, 3, 4, 5, 6, 7});
    check("форма: прямой обход", tree.preOrder(), {4, 2, 1, 3, 6, 5, 7});
    check("высота 3 (в обычном BST было бы 7)", tree.height() == 3);
    check("size == 7", tree.size() == 7);
    check("дубликат 5 не вставляется", !tree.insert(5) && tree.size() == 7);
    check("дерево корректно", tree.isValid());
    std::cout << "\n";
}

// ---------------- Поиск ----------------
void testSearch() {
    std::cout << "=========== ПОИСК ===========\n\n";
    AVLTree<int> tree;
    check("в пустом дереве ничего нет", !tree.contains(1));

    for (int v = 1; v <= 7; ++v) tree.insert(v);
    check("находит корень 4", tree.contains(4));
    check("находит листья 1 и 7", tree.contains(1) && tree.contains(7));
    check("находит внутренний 6", tree.contains(6));
    check("не находит 0, 8, 100", !tree.contains(0) && !tree.contains(8) && !tree.contains(100));
    std::cout << "\n";
}

// ---------------- Удаление ----------------
void testRemove() {
    std::cout << "=========== УДАЛЕНИЕ ===========\n\n";
    AVLTree<int> tree;
    for (int v = 1; v <= 7; ++v) tree.insert(v);
    tree.setTrace(true);

    /*
       Старт:     4
                /   \
               2     6
              / \   / \
             1   3 5   7
    */

    check("удаление отсутствующего 100 -> false", !tree.remove(100));

    tree.remove(1);  // лист, поворотов нет
    check("удалили лист 1", tree.preOrder(), {4, 2, 3, 6, 5, 7});
    check("корректно", tree.isValid());

    tree.remove(2);  // один ребёнок (3) встаёт на место 2
    check("удалили 2 (один ребёнок)", tree.preOrder(), {4, 3, 6, 5, 7});
    check("корректно", tree.isValid());

    /*
       Удаляем 3: у 4 слева пусто (0), справа высота 2 -> баланс -2.
       У правого ребёнка 6 баланс 0 -> случай RR, малый левый поворот вокруг 4:
             6
           /   \
          4     7
           \
            5
    */
    tree.remove(3);
    check("удалили 3 -> малый левый поворот, корень 6", tree.preOrder(), {6, 4, 5, 7});
    check("корректно", tree.isValid());

    /*
       Удаляем корень 6 (два ребёнка): преемник 7 копируется в корень.
       Остаётся 7 с левым поддеревом 4 -> 5: баланс +2, у 4 баланс -1 —
       это случай LR, большой правый поворот: малый левый вокруг 4,
       потом малый правый вокруг 7:
             5
            / \
           4   7
    */
    tree.remove(6);
    check("удалили корень 6 -> большой правый поворот, корень 5", tree.preOrder(), {5, 4, 7});
    check("корректно", tree.isValid());

    for (int v : {4, 5, 7}) tree.remove(v);
    check("удалили всё -> пустое", tree.empty() && tree.height() == 0);

    tree.setTrace(false);
    tree.insert(42);
    check("вставка после опустошения", tree.contains(42) && tree.size() == 1);
    std::cout << "\n";
}

// ---------------- Случайные операции, сверка с std::set ----------------
// std::set — стандартное сбалансированное дерево поиска; если наше дерево
// хранит тот же набор чисел и после каждой операции остаётся корректным
// AVL-деревом — значит, вставка, удаление и повороты работают.
void testRandomAgainstSet() {
    std::cout << "=========== СЛУЧАЙНЫЕ ОПЕРАЦИИ: СВЕРКА С std::set ===========\n\n";
    AVLTree<int> tree;
    std::set<int> reference;

    std::mt19937 rng(2025);
    std::uniform_int_distribution<int> value(1, 300);
    std::uniform_int_distribution<int> action(0, 2);

    const int operations = 5000;
    int mismatches = 0;
    for (int op = 0; op < operations; ++op) {
        int v = value(rng);
        if (action(rng) == 0) {                     // удаление в 1 случае из 3
            bool a = tree.remove(v);
            bool b = reference.erase(v) > 0;
            if (a != b) ++mismatches;
        } else {
            bool a = tree.insert(v);
            bool b = reference.insert(v).second;
            if (a != b) ++mismatches;
        }
        if (!tree.isValid() || tree.size() != reference.size()) ++mismatches;
    }

    std::vector<int> expected(reference.begin(), reference.end());
    check(std::to_string(operations) + " операций: дерево всегда корректно, расхождений = "
          + std::to_string(mismatches), mismatches == 0);
    check("в конце тот же набор чисел, что в std::set", tree.inOrder() == expected);
    std::cout << "\n";
}

// ---------------- 15000 элементов, с таймером ----------------
double elapsedMs(std::chrono::steady_clock::time_point start) {
    auto finish = std::chrono::steady_clock::now();
    return std::chrono::duration<double, std::milli>(finish - start).count();
}

std::string formatMs(double ms) {
    std::ostringstream out;
    out << std::fixed << std::setprecision(3) << ms << " мс";
    return out.str();
}

// Проверяет одно дерево из 15000 чисел: вставка, поиск, удаление половины
void testLargeCase(const std::string& name, const std::vector<int>& values) {
    std::cout << name << ":\n";
    const int n = static_cast<int>(values.size());

    // Теоретическая граница высоты AVL-дерева: < 1.44 * log2(n + 2)
    const double maxHeight = 1.44 * std::log2(n + 2.0);

    AVLTree<int> tree;

    auto start = std::chrono::steady_clock::now();
    for (int v : values) tree.insert(v);
    double msInsert = elapsedMs(start);

    std::ostringstream heightInfo;
    heightInfo << "высота " << tree.height() << " (граница AVL " << std::fixed
               << std::setprecision(1) << maxHeight << ", обычное BST до " << n << ")";
    check("вставка " + std::to_string(n) + ": " + formatMs(msInsert), tree.size() == values.size());
    check(heightInfo.str(), tree.height() <= maxHeight);
    check("дерево корректно", tree.isValid());

    start = std::chrono::steady_clock::now();
    bool allFound = true;
    for (int v : values) {
        if (!tree.contains(v)) allFound = false;
    }
    double msSearch = elapsedMs(start);
    check("поиск всех " + std::to_string(n) + ": " + formatMs(msSearch), allFound);

    // Удаляем каждое второе значение (в порядке вставки)
    start = std::chrono::steady_clock::now();
    for (int i = 0; i < n; i += 2) tree.remove(values[i]);
    double msRemove = elapsedMs(start);

    bool rightOnesLeft = true;
    for (int i = 0; i < n; ++i) {
        bool shouldBeThere = (i % 2 == 1);
        if (tree.contains(values[i]) != shouldBeThere) rightOnesLeft = false;
    }
    check("удаление половины: " + formatMs(msRemove) + ", осталось "
          + std::to_string(tree.size()), tree.size() == values.size() / 2 && rightOnesLeft);
    check("после удаления корректно, высота " + std::to_string(tree.height()), tree.isValid());
    std::cout << "\n";
}

void testLarge() {
    std::cout << "=========== 15000 ЭЛЕМЕНТОВ ===========\n\n";
    const int n = 15000;

    // По возрастанию — худший случай для обычного BST (цепочка)
    std::vector<int> ascending(n);
    for (int i = 0; i < n; ++i) ascending[i] = i + 1;

    // Случайный порядок тех же чисел
    std::vector<int> shuffled = ascending;
    std::mt19937 rng(15000);
    std::shuffle(shuffled.begin(), shuffled.end(), rng);

    testLargeCase("По возрастанию 1..15000", ascending);
    testLargeCase("Случайный порядок", shuffled);
}

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
    testRotations();
    testInsert();
    testSearch();
    testRemove();
    testRandomAgainstSet();
    testLarge();
    return 0;
}
