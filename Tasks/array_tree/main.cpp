#include "ArrayBinaryTree.hpp"
#include "../binary_tree/BinaryTree.hpp" // для сверки с деревом на указателях
#include <string>
#include <random>
#include <algorithm> // std::sort — эталон для проверки сортировки
#include <limits>    // std::numeric_limits<int>::max() в тестах
#include <chrono>    // таймер для сортировок на 15000 элементах
#include <iomanip>   // std::setprecision
#include <sstream>   // std::ostringstream

#ifdef _WIN32
#include <windows.h>
#endif

// ==================== ПРОВЕРКА РАБОТЫ ====================

void check(const std::string& name, bool ok) {
    std::cout << (ok ? "  OK      " : "  ОШИБКА  ") << name << "\n";
}

// Сравнивает результат обхода с ожидаемым и печатает OK / ОШИБКА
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

// ---------------- Индексы: как массив превращается в дерево ----------------
void testIndices() {
    std::cout << "=========== ИНДЕКСЫ: left = 2i+1, right = 2i+2, parent = (i-1)/2 ===========\n\n";
    ArrayBinaryTree<int> tree;
    for (int i = 1; i <= 6; ++i) tree.insert(i);

    //         1          [0]
    //       /   \        (справа — индексы в массиве)
    //      2     3       [1] [2]
    //     / \   /
    //    4   5 6         [3] [4] [5]
    tree.printArray();
    std::cout << "\n";

    check("у [0] есть оба ребёнка ([1] и [2])", tree.hasLeft(0) && tree.hasRight(0));
    check("у [2] только левый ребёнок [5]", tree.hasLeft(2) && !tree.hasRight(2));
    check("у [3], [4], [5] детей нет (листья)",
          !tree.hasLeft(3) && !tree.hasLeft(4) && !tree.hasLeft(5));
    std::cout << "\n";
}

// Выполняет f и проверяет, что оно бросило std::out_of_range
template <typename F>
void checkThrows(const std::string& name, F f) {
    try {
        f();
        check(name + " -> исключения НЕ было", false);
    } catch (const std::out_of_range& e) {
        check(name + " -> out_of_range: " + e.what(), true);
    }
}

// ---------------- г) Возврат элемента по индексу ----------------
void testGetByIndex() {
    std::cout << "=========== ВОЗВРАТ ЭЛЕМЕНТА ПО ИНДЕКСУ ===========\n\n";
    ArrayBinaryTree<int> tree;
    for (int i = 1; i <= 6; ++i) tree.insert(i);
    // индекс:   0  1  2  3  4  5
    // значение: 1  2  3  4  5  6

    check("get(0) == 1 (корень)", tree.get(0) == 1);
    check("get(5) == 6 (последний)", tree.get(5) == 6);
    check("left(0) == 2, right(0) == 3", tree.left(0) == 2 && tree.right(0) == 3);
    check("left(1) == 4, right(1) == 5", tree.left(1) == 4 && tree.right(1) == 5);
    check("left(2) == 6", tree.left(2) == 6);
    check("parent(5) == 3  ((5-1)/2 = 2)", tree.parent(5) == 3);
    check("parent(4) == 2  ((4-1)/2 = 1)", tree.parent(4) == 2);
    check("parent(1) == parent(2) == 1", tree.parent(1) == 1 && tree.parent(2) == 1);

    checkThrows("get(6)", [&] { tree.get(6); });
    checkThrows("right(2)", [&] { tree.right(2); });
    checkThrows("left(3)", [&] { tree.left(3); });
    checkThrows("parent(0)", [&] { tree.parent(0); });

    ArrayBinaryTree<int> empty;
    checkThrows("get(0) у пустого дерева", [&] { empty.get(0); });
    std::cout << "\n";
}

// ---------------- д) Турнирная сортировка ----------------

// Для проверки устойчивости: сравниваются только по key,
// а order запоминает исходную позицию в массиве
struct Item {
    int key;
    int order;
    bool operator<(const Item& other) const { return key < other.key; }
};
std::ostream& operator<<(std::ostream& os, const Item& item) { return os << item.key; }

void checkSort(const std::string& name, std::vector<int> arr) {
    std::vector<int> expected = arr;
    std::sort(expected.begin(), expected.end());
    ArrayBinaryTree<int>::tournamentSort(arr);
    check(name, arr, expected);
}

void testTournamentSort() {
    std::cout << "=========== ТУРНИРНАЯ СОРТИРОВКА ===========\n\n";

    std::cout << "Пошагово для [5, 3, 8, 1, 9] (дерево по уровням, \"-\" — выбыл):\n";
    std::vector<int> demo = {5, 3, 8, 1, 9};
    ArrayBinaryTree<int>::tournamentSort(demo, true);
    check("результат", demo, {1, 3, 5, 8, 9});
    std::cout << "\n";

    checkSort("обычный          ", {5, 3, 8, 1, 9, 2, 7});
    checkSort("уже отсортирован ", {1, 2, 3, 4, 5});
    checkSort("в обратном порядке", {5, 4, 3, 2, 1});
    checkSort("с повторами      ", {4, 1, 4, 2, 1, 4});
    checkSort("отрицательные    ", {0, -3, 7, -1, -3});
    checkSort("два элемента     ", {2, 1});
    checkSort("один элемент     ", {42});
    checkSort("пустой           ", {});

    std::vector<std::string> words = {"груша", "яблоко", "инжир", "банан"};
    ArrayBinaryTree<std::string>::tournamentSort(words);
    check("строки: банан груша инжир яблоко",
          words == std::vector<std::string>{"банан", "груша", "инжир", "яблоко"});

    std::mt19937 rng(777);
    std::uniform_int_distribution<int> value(-1000, 1000);
    bool allOk = true;
    for (int size = 0; size <= 300; ++size) {   // все размеры от 0 до 300
        std::vector<int> arr(size);
        for (int& x : arr) x = value(rng);
        std::vector<int> expected = arr;
        std::sort(expected.begin(), expected.end());
        ArrayBinaryTree<int>::tournamentSort(arr);
        if (arr != expected) allOk = false;
    }
    check("случайные массивы всех размеров 0..300 совпадают с std::sort", allOk);

    // Устойчивость: равные ключи должны остаться в исходном порядке.
    // Ключи 0..4 на массиве до 200 элементов — повторов очень много.
    // Эталон — std::stable_sort, он гарантированно устойчивый.
    bool stable = true;
    for (int size = 0; size <= 200; ++size) {
        std::vector<Item> items(size);
        for (int i = 0; i < size; ++i) items[i] = {int(rng() % 5), i};
        std::vector<Item> expected = items;
        std::stable_sort(expected.begin(), expected.end());
        ArrayBinaryTree<Item>::tournamentSort(items);
        for (int i = 0; i < size; ++i) {
            if (items[i].key != expected[i].key || items[i].order != expected[i].order) stable = false;
        }
    }
    check("устойчивость: равные элементы сохраняют исходный порядок", stable);
    std::cout << "\n";
}

// ---------------- д) Турнирная сортировка, упрощённый вариант ----------------
void checkSortSimple(const std::string& name, std::vector<int> arr) {
    std::vector<int> expected = arr;
    std::sort(expected.begin(), expected.end());
    ArrayBinaryTree<int>::tournamentSortSimple(arr);
    check(name, arr, expected);
}

void testTournamentSortSimple() {
    std::cout << "=========== ТУРНИРНАЯ СОРТИРОВКА (УПРОЩЁННАЯ) ===========\n\n";

    std::cout << "Пошагово для [5, 3, 8, 1, 9] (в дереве сами числа, \"-\" — INF, выбыл):\n";
    std::vector<int> demo = {5, 3, 8, 1, 9};
    ArrayBinaryTree<int>::tournamentSortSimple(demo, true);
    check("результат", demo, {1, 3, 5, 8, 9});
    std::cout << "\n";

    checkSortSimple("обычный          ", {5, 3, 8, 1, 9, 2, 7});
    checkSortSimple("уже отсортирован ", {1, 2, 3, 4, 5});
    checkSortSimple("в обратном порядке", {5, 4, 3, 2, 1});
    checkSortSimple("с повторами      ", {4, 1, 4, 2, 1, 4});
    checkSortSimple("отрицательные    ", {0, -3, 7, -1, -3});
    checkSortSimple("с INT_MAX        ", {7, std::numeric_limits<int>::max(), 1,
                                          std::numeric_limits<int>::max(), 3});
    checkSortSimple("два элемента     ", {2, 1});
    checkSortSimple("один элемент     ", {42});
    checkSortSimple("пустой           ", {});

    std::vector<double> reals = {2.5, -1.0, 3.75, 0.0, -1.0};
    ArrayBinaryTree<double>::tournamentSortSimple(reals);
    check("double: -1 -1 0 2.5 3.75",
          reals == std::vector<double>{-1.0, -1.0, 0.0, 2.5, 3.75});

    // Случайные массивы всех размеров: мало разных значений (много повторов)
    // и иногда INT_MAX — то же число, что служит "бесконечностью"
    std::mt19937 rng(2024);
    std::uniform_int_distribution<int> small(-5, 5);
    bool allOk = true;
    for (int size = 0; size <= 300; ++size) {
        std::vector<int> arr(size);
        for (int& x : arr) x = (rng() % 10 == 0) ? std::numeric_limits<int>::max() : small(rng);
        std::vector<int> expected = arr;
        std::sort(expected.begin(), expected.end());
        ArrayBinaryTree<int>::tournamentSortSimple(arr);
        if (arr != expected) allOk = false;
    }
    check("случайные массивы 0..300 (повторы и INT_MAX) совпадают с std::sort", allOk);
    std::cout << "\n";
}

// ---------------- Пирамидальная сортировка ----------------
void checkHeapSort(const std::string& name, std::vector<int> arr) {
    std::vector<int> expected = arr;
    std::sort(expected.begin(), expected.end());
    ArrayBinaryTree<int>::heapSort(arr);
    check(name, arr, expected);
}

void testHeapSort() {
    std::cout << "=========== ПИРАМИДАЛЬНАЯ СОРТИРОВКА ===========\n\n";

    std::cout << "Пошагово для [5, 3, 8, 1, 9] (пирамида по уровням, после \"|\" — готовый хвост):\n";
    std::vector<int> demo = {5, 3, 8, 1, 9};
    ArrayBinaryTree<int>::heapSort(demo, true);
    check("результат", demo, {1, 3, 5, 8, 9});
    std::cout << "\n";

    checkHeapSort("обычный          ", {5, 3, 8, 1, 9, 2, 7});
    checkHeapSort("уже отсортирован ", {1, 2, 3, 4, 5});
    checkHeapSort("в обратном порядке", {5, 4, 3, 2, 1});
    checkHeapSort("с повторами      ", {4, 1, 4, 2, 1, 4});
    checkHeapSort("отрицательные    ", {0, -3, 7, -1, -3});
    checkHeapSort("все одинаковые   ", {7, 7, 7, 7});
    checkHeapSort("два элемента     ", {2, 1});
    checkHeapSort("один элемент     ", {42});
    checkHeapSort("пустой           ", {});

    std::vector<std::string> words = {"груша", "яблоко", "инжир", "банан"};
    ArrayBinaryTree<std::string>::heapSort(words);
    check("строки: банан груша инжир яблоко",
          words == std::vector<std::string>{"банан", "груша", "инжир", "яблоко"});

    std::mt19937 rng(31337);
    std::uniform_int_distribution<int> value(-1000, 1000);
    bool allOk = true;
    for (int size = 0; size <= 300; ++size) {   // все размеры от 0 до 300
        std::vector<int> arr(size);
        for (int& x : arr) x = value(rng);
        std::vector<int> expected = arr;
        std::sort(expected.begin(), expected.end());
        ArrayBinaryTree<int>::heapSort(arr);
        if (arr != expected) allOk = false;
    }
    check("случайные массивы всех размеров 0..300 совпадают с std::sort", allOk);
    std::cout << "\n";
}

// ---------- Турнирные и пирамидальная сортировки на 15000 элементах, с таймером ----------
// Все сортируют ОДИН И ТОТ ЖЕ случайный массив (каждая свою копию),
// результат сверяется с std::sort, время меряется std::chrono::steady_clock.
template <typename Sort>
double timeSortMs(std::vector<int>& arr, Sort sort) {
    auto start = std::chrono::steady_clock::now();
    sort(arr);
    auto finish = std::chrono::steady_clock::now();
    return std::chrono::duration<double, std::milli>(finish - start).count();
}

// Время в миллисекундах с тремя знаками после запятой
std::string formatMs(double ms) {
    std::ostringstream out;
    out << std::fixed << std::setprecision(3) << ms << " мс";
    return out.str();
}

void testSortTiming() {
    std::cout << "=========== СОРТИРОВКИ НА 15000 ЭЛЕМЕНТАХ ===========\n\n";

    const int n = 15000;
    std::mt19937 rng(15000);
    std::uniform_int_distribution<int> value(-1000000, 1000000);
    std::vector<int> input(n);
    for (int& x : input) x = value(rng);

    std::vector<int> expected = input;
    std::sort(expected.begin(), expected.end());

    std::vector<int> a = input;
    double msFull = timeSortMs(a, [](std::vector<int>& v) {
        ArrayBinaryTree<int>::tournamentSort(v);
    });

    std::vector<int> b = input;
    double msSimple = timeSortMs(b, [](std::vector<int>& v) {
        ArrayBinaryTree<int>::tournamentSortSimple(v);
    });

    check("tournamentSort       (номера участников): " + formatMs(msFull), a == expected);
    check("tournamentSortSimple (сами числа):        " + formatMs(msSimple), b == expected);

    std::vector<int> c = input;
    double msHeap = timeSortMs(c, [](std::vector<int>& v) {
        ArrayBinaryTree<int>::heapSort(v);
    });
    check("heapSort             (пирамида):          " + formatMs(msHeap), c == expected);
    std::cout << "\n";
}

// ---------------- Пирамидальная сортировка на 15000 элементах, разные входы ----------------
// Пирамидальная сортировка работает за O(n log n) на ЛЮБЫХ данных — у неё
// нет плохого случая. Проверяем это на пяти видах массивов по 15000 чисел:
// каждый сверяется с std::sort, время меряется таймером.
void testHeapSortLarge() {
    std::cout << "=========== ПИРАМИДАЛЬНАЯ СОРТИРОВКА: 15000 ЭЛЕМЕНТОВ ===========\n\n";

    const int n = 15000;
    std::mt19937 rng(42);

    std::vector<int> random(n);
    std::uniform_int_distribution<int> anyValue(-1000000, 1000000);
    for (int& x : random) x = anyValue(rng);

    std::vector<int> ascending(n);
    for (int i = 0; i < n; ++i) ascending[i] = i;

    std::vector<int> descending(n);
    for (int i = 0; i < n; ++i) descending[i] = n - i;

    std::vector<int> allEqual(n, 7);

    std::vector<int> manyDuplicates(n);
    std::uniform_int_distribution<int> fewValues(0, 9);   // всего 10 разных чисел
    for (int& x : manyDuplicates) x = fewValues(rng);

    struct Case {
        std::string name;
        std::vector<int> data;
    };
    std::vector<Case> cases = {
        {"случайные          ", random},
        {"уже отсортированный", ascending},
        {"обратный порядок   ", descending},
        {"все одинаковые     ", allEqual},
        {"много повторов     ", manyDuplicates},
    };

    for (Case& c : cases) {
        std::vector<int> expected = c.data;
        std::sort(expected.begin(), expected.end());

        double ms = timeSortMs(c.data, [](std::vector<int>& v) {
            ArrayBinaryTree<int>::heapSort(v);
        });
        check(c.name + ": " + formatMs(ms), c.data == expected);
    }
    std::cout << "\n";
}

// ---------------- Вставка и удаление (тот же сценарий, что в задаче 1) ----------------
void testInsertRemove() {
    std::cout << "=========== ВСТАВКА И УДАЛЕНИЕ ===========\n\n";
    ArrayBinaryTree<int> tree;

    check("пустое дерево", tree.levelOrder(), {});

    for (int i = 1; i <= 7; ++i) tree.insert(i);
    check("добавили 1..7              ", tree.levelOrder(), {1, 2, 3, 4, 5, 6, 7});

    tree.remove(3);
    check("удалили 3 (на её место 7)  ", tree.levelOrder(), {1, 2, 7, 4, 5, 6});

    tree.remove(6);
    check("удалили 6 (последний)      ", tree.levelOrder(), {1, 2, 7, 4, 5});

    tree.remove(1);
    check("удалили 1 (корень, встала 5)", tree.levelOrder(), {5, 2, 7, 4});

    check("удаление 100 -> false", !tree.remove(100));
    check("после неудачного удаления  ", tree.levelOrder(), {5, 2, 7, 4});

    for (int v : {4, 7, 2, 5}) tree.remove(v);
    check("удалили всё                ", tree.levelOrder(), {});
    check("size == 0", tree.size() == 0 && tree.empty());

    tree.insert(10);
    tree.insert(20);
    check("добавили после опустошения ", tree.levelOrder(), {10, 20});

    check("contains(20)", tree.contains(20));
    check("find(20) == 1 (левый ребёнок корня)", tree.find(20) == 1);
    check("find(99) == size() — нет такого", tree.find(99) == tree.size());
    std::cout << "\n";
}

// ---------------- Обходы (те же ожидания, что в задаче 2) ----------------
void testTraversals() {
    std::cout << "=========== ОБХОДЫ ===========\n\n";

    {
        ArrayBinaryTree<int> tree;
        for (int i = 1; i <= 7; ++i) tree.insert(i);
        std::cout << "Дерево 1..7 (полное):\n";
        check("левый прямой       ", tree.preOrderLeft(),      {1, 2, 4, 5, 3, 6, 7});
        check("левый обратный     ", tree.postOrderLeft(),     {4, 5, 2, 6, 7, 3, 1});
        check("правый прямой      ", tree.preOrderRight(),     {1, 3, 7, 6, 2, 5, 4});
        check("правый обратный    ", tree.postOrderRight(),    {7, 6, 3, 5, 4, 2, 1});
        check("в ширину           ", tree.levelOrder(),        {1, 2, 3, 4, 5, 6, 7});
        check("обратный в ширину  ", tree.reverseLevelOrder(), {4, 5, 6, 7, 2, 3, 1});
        std::cout << "\n";
    }

    {
        ArrayBinaryTree<int> tree;
        for (int i = 1; i <= 6; ++i) tree.insert(i);
        std::cout << "Дерево 1..6 (у 3 нет правого ребёнка):\n";
        check("левый прямой       ", tree.preOrderLeft(),      {1, 2, 4, 5, 3, 6});
        check("левый обратный     ", tree.postOrderLeft(),     {4, 5, 2, 6, 3, 1});
        check("правый прямой      ", tree.preOrderRight(),     {1, 3, 6, 2, 5, 4});
        check("правый обратный    ", tree.postOrderRight(),    {6, 3, 5, 4, 2, 1});
        check("в ширину           ", tree.levelOrder(),        {1, 2, 3, 4, 5, 6});
        check("обратный в ширину  ", tree.reverseLevelOrder(), {4, 5, 6, 2, 3, 1});
        std::cout << "\n";
    }

    {
        ArrayBinaryTree<int> tree;
        tree.insert(42);
        std::cout << "Дерево из одного узла:\n";
        check("левый прямой       ", tree.preOrderLeft(),      {42});
        check("левый обратный     ", tree.postOrderLeft(),     {42});
        check("правый прямой      ", tree.preOrderRight(),     {42});
        check("правый обратный    ", tree.postOrderRight(),    {42});
        check("в ширину           ", tree.levelOrder(),        {42});
        check("обратный в ширину  ", tree.reverseLevelOrder(), {42});
        std::cout << "\n";
    }

    {
        ArrayBinaryTree<int> tree;
        std::cout << "Пустое дерево:\n";
        check("левый прямой       ", tree.preOrderLeft(),      {});
        check("левый обратный     ", tree.postOrderLeft(),     {});
        check("правый прямой      ", tree.preOrderRight(),     {});
        check("правый обратный    ", tree.postOrderRight(),    {});
        check("в ширину           ", tree.levelOrder(),        {});
        check("обратный в ширину  ", tree.reverseLevelOrder(), {});
        std::cout << "\n";
    }
}

// ---------------- Сверка с деревом на указателях (задача 1) ----------------
// Делаем одни и те же случайные вставки и удаления в обоих деревьях
// и после каждой операции сравниваем все 6 обходов.
void testSameAsPointerTree() {
    std::cout << "=========== СВЕРКА С ДЕРЕВОМ НА УКАЗАТЕЛЯХ ===========\n\n";
    ArrayBinaryTree<int> arrayTree;
    BinaryTree<int> pointerTree;

    std::mt19937 rng(12345); // фиксированное зерно: запуск всегда одинаковый
    std::uniform_int_distribution<int> value(1, 30);
    std::uniform_int_distribution<int> action(0, 2);

    const int operations = 2000;
    int mismatches = 0;
    for (int op = 0; op < operations; ++op) {
        int v = value(rng);
        if (action(rng) == 0) {          // удаление в 1 случае из 3
            bool a = arrayTree.remove(v);
            bool p = pointerTree.remove(v);
            if (a != p) ++mismatches;
        } else {
            arrayTree.insert(v);
            pointerTree.insert(v);
        }

        bool same = arrayTree.size()              == pointerTree.size()
                 && arrayTree.preOrderLeft()      == pointerTree.preOrderLeft()
                 && arrayTree.postOrderLeft()     == pointerTree.postOrderLeft()
                 && arrayTree.preOrderRight()     == pointerTree.preOrderRight()
                 && arrayTree.postOrderRight()    == pointerTree.postOrderRight()
                 && arrayTree.levelOrder()        == pointerTree.levelOrder()
                 && arrayTree.reverseLevelOrder() == pointerTree.reverseLevelOrder();
        if (!same) ++mismatches;
    }

    check(std::to_string(operations) + " случайных операций: все обходы совпадают, расхождений = "
          + std::to_string(mismatches), mismatches == 0);
    std::cout << "\n";
}

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
    testIndices();
    testInsertRemove();
    testTraversals();
    testSameAsPointerTree();
    testGetByIndex();
    testTournamentSort();
    testTournamentSortSimple();
    testHeapSort();
    testSortTiming();
    testHeapSortLarge();
    return 0;
}
