#include "AVLTree.hpp"

#ifdef _WIN32
#include <windows.h>
#endif

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif

    // =========== ТЕСТ: вставка и удаление с проверкой детей ===========
    // Печать дерева: корень слева, правое поддерево сверху,
    // в скобках — баланс узла.
    std::cout << "=========== ТЕСТ: вставка и удаление ===========\n\n";

    AVLTree<int> a;      // пустое дерево
    a.setTrace(true);    // печатать вставки, удаления и повороты

    // ---- Вставляем 1, 2: пока всё в порядке, 2 — правый ребёнок 1 ----
    std::cout << "Вставляем 1 и 2:\n";
    a.insert(1);
    a.insert(2);
    a.printChildren(1);
    a.print();
    std::cout << "\n";

    // ---- Вставляем 3: всё ушло бы вправо (1 -> 2 -> 3), поэтому поворот ----
    std::cout << "Вставляем 3 (цепочка вправо -> малый левый поворот):\n";
    a.insert(3);
    a.printChildren(2);   // 2 стал корнем: левый 1, правый 3
    a.printChildren(1);
    a.printChildren(3);
    a.print();
    std::cout << "\n";

    // ---- Вставляем 4 и 5: перевес у узла 3 -> поворот внутри дерева ----
    std::cout << "Вставляем 4 и 5:\n";
    a.insert(4);
    a.insert(5);
    a.printChildren(2);
    a.printChildren(4);   // 4 поднялся на место 3: левый 3, правый 5
    a.print();
    std::cout << "\n";

    // ---- Вставляем 6: перевес у корня 2 -> корнем становится 4 ----
    std::cout << "Вставляем 6:\n";
    a.insert(6);
    a.printChildren(4);
    a.printChildren(2);
    a.printChildren(5);
    a.print();
    std::cout << "\n";

    // ---- Удаляем 1 и 2: поворотов не нужно ----
    std::cout << "Удаляем 1 и 2:\n";
    a.remove(1);
    a.remove(2);          // у 2 один ребёнок (3) — он встаёт на место 2
    a.printChildren(4);
    a.print();
    std::cout << "\n";

    // ---- Удаляем 3: у 4 слева пусто, справа 5 -> 6, перевес -> поворот ----
    std::cout << "Удаляем 3 (перевес справа -> малый левый поворот):\n";
    a.remove(3);
    a.printChildren(5);   // 5 стал корнем: левый 4, правый 6
    a.printChildren(4);
    a.print();
    std::cout << "\n";

    // ---- Числа, которого нет ----
    std::cout << "Удаляем 100 и спрашиваем его детей:\n";
    std::cout << "  remove(100) вернул " << (a.remove(100) ? "true" : "false") << "\n";
    a.printChildren(100);

    return 0;
}
