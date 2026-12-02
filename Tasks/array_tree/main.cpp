#include "ArrayBinaryTree.hpp"

#ifdef _WIN32
#include <windows.h>
#endif

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif

    // =========== ТЕСТ 1: вставка + турнирная сортировка ===========
    {
        std::cout << "=========== ТЕСТ 1: вставка и турнирная сортировка ===========\n\n";

        ArrayBinaryTree<int> a;     // пустое дерево
        a.setTrace(true);           // печатать все шаги

        std::cout << "Вставка:\n";
        for (int v : {5, 3, 8, 1, 9}) a.insert(v);

        std::cout << "\nДерево (массив и связи):\n";
        a.printArray();

        std::cout << "\nТурнирная сортировка (дерево турнира по уровням, \"-\" — выбыл):\n";
        a.tournamentSortSimple();

        std::cout << "\nРезультат: ";
        a.printLevelOrder();
        std::cout << "\n";
    }

    // =========== ТЕСТ 2: вставка + пирамидальная сортировка ===========
    {
        std::cout << "=========== ТЕСТ 2: вставка и пирамидальная сортировка ===========\n\n";

        ArrayBinaryTree<int> a;
        a.setTrace(true);

        std::cout << "Вставка:\n";
        for (int v : {5, 3, 8, 1, 9}) a.insert(v);

        std::cout << "\nДерево (массив и связи):\n";
        a.printArray();

        std::cout << "\nПирамидальная сортировка (пирамида по уровням, после \"|\" — готовый хвост):\n";
        a.heapSort();

        std::cout << "\nРезультат: ";
        a.printLevelOrder();
        std::cout << "\n";
    }

    return 0;
}
