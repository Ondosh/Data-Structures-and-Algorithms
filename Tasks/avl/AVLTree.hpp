#pragma once

#include <iostream>
#include <vector>
#include <initializer_list>
#include <algorithm> // std::max
#include <cstdlib>   // std::abs

// =========================================================================
// AVL-ДЕРЕВО
// =========================================================================
//
// Это бинарное дерево поиска (BST) из Tasks/bst — "слева меньше, справа
// больше", — которое САМО СЕБЯ БАЛАНСИРУЕТ.
//
// Зачем: обычное BST при вставке 1, 2, 3, 4, ... вырождается в цепочку,
// и поиск становится O(n). AVL-дерево после каждой вставки и удаления
// чинит себя поворотами и всегда остаётся низким: высота <= 1.44 * log2(n).
// Поэтому поиск, вставка и удаление — всегда O(log n).
//
// ПРАВИЛО AVL — для КАЖДОГО узла:
//
//     | высота(левое поддерево) - высота(правое поддерево) | <= 1
//
// Разницу высот называем БАЛАНСОМ узла (balance factor):
//     balance = height(left) - height(right)
//     -1, 0, +1  — всё хорошо;
//     +2         — перевес СЛЕВА, нужен поворот;
//     -2         — перевес СПРАВА, нужен поворот.
//
// Высота: пустое поддерево = 0, лист = 1, узел = 1 + max(высоты детей).
// Каждый узел хранит свою высоту, чтобы не пересчитывать её обходом.
//
// Как работают вставка и удаление:
//   1) делаем всё как в обычном BST (спуск по правилу "меньше — влево");
//   2) на ОБРАТНОМ пути от места изменения к корню в каждом узле:
//        - пересчитываем высоту;
//        - если баланс стал +2 или -2 — поворачиваем (rebalance).
// Поэтому insert и remove здесь рекурсивные: рекурсия сама проходит
// обратный путь, когда вызовы возвращаются наверх.
//
// Повороты описаны ниже, у функций smallRotateRight / smallRotateLeft
// (малые повороты), bigRotateRight / bigRotateLeft (большие) и rebalance.
//
// trace: setTrace(true) печатает каждый поворот.

template <typename T>
class AVLTree {
private:
    struct Node {
        T data;
        Node* left;
        Node* right;
        int height;  // высота поддерева с корнем в этом узле (лист = 1)

        explicit Node(const T& value)
            : data(value), left(nullptr), right(nullptr), height(1) {}
    };

    Node* root_;   // корень (nullptr, если дерево пустое)
    size_t size_;  // количество узлов
    bool trace_;   // печатать ли повороты

    // ---------------------------------------------------------------
    // ВЫСОТА И БАЛАНС
    // ---------------------------------------------------------------

    static int height(Node* node) {
        return node ? node->height : 0;   // у пустого поддерева высота 0
    }

    // > 0 — левое поддерево выше, < 0 — правое выше
    static int balanceFactor(Node* node) {
        return height(node->left) - height(node->right);
    }

    // Высота узла по высотам детей. Дети должны быть уже посчитаны.
    static void updateHeight(Node* node) {
        node->height = 1 + std::max(height(node->left), height(node->right));
    }

    // ---------------------------------------------------------------
    // ПОВОРОТЫ
    // ---------------------------------------------------------------
    // Поворот меняет форму поддерева, но СОХРАНЯЕТ правило BST:
    // симметричный обход до и после поворота одинаковый.
    // Каждый поворот — это переставить 3 указателя и пересчитать 2 высоты.
    //
    // Функция возвращает НОВЫЙ корень поддерева: вызывающий код должен
    // подвесить его на место старого (node->left = rotate...(...)).

    /*
       МАЛЫЙ ПРАВЫЙ ПОВОРОТ вокруг x — когда перевес СЛЕВА (случай LL):

              x                    y
             / \                  / \
            y   C      ->        A   x
           / \                      / \
          A   B                    B   C

       y поднимается, x опускается вправо.
       B был правым ребёнком y — становится левым ребёнком x.
       Порядок A < y < B < x < C сохраняется.
    */
    Node* smallRotateRight(Node* x) {
        Node* y = x->left;
        Node* B = y->right;

        y->right = x;
        x->left = B;

        updateHeight(x);  // сначала x: теперь он ребёнок y
        updateHeight(y);

        if (trace_) std::cout << "    малый правый поворот вокруг " << x->data
                              << ": наверх поднялся " << y->data << "\n";
        return y;
    }

    /*
       МАЛЫЙ ЛЕВЫЙ ПОВОРОТ вокруг x — зеркально, когда перевес СПРАВА (случай RR):

            x                        y
           / \                      / \
          A   y        ->          x   C
             / \                  / \
            B   C                A   B

       y поднимается, x опускается влево.
       B был левым ребёнком y — становится правым ребёнком x.
    */
    Node* smallRotateLeft(Node* x) {
        Node* y = x->right;
        Node* B = y->left;

        y->left = x;
        x->right = B;

        updateHeight(x);  // сначала x: теперь он ребёнок y
        updateHeight(y);

        if (trace_) std::cout << "    малый левый поворот вокруг " << x->data
                              << ": наверх поднялся " << y->data << "\n";
        return y;
    }

    // БОЛЬШИЕ ПОВОРОТЫ — для "зигзага" — это ровно два малых.
    // Название — по второму повороту, который делается вокруг самого узла.

    // Большой правый поворот (случай LR): малый левый вокруг ЛЕВОГО ребёнка
    // выпрямляет зигзаг в линию (получаем LL), потом малый правый вокруг узла.
    Node* bigRotateRight(Node* node) {
        if (trace_) std::cout << "    большой правый поворот вокруг " << node->data << ":\n";
        node->left = smallRotateLeft(node->left);
        return smallRotateRight(node);
    }

    // Большой левый поворот (случай RL): малый правый вокруг ПРАВОГО ребёнка
    // выпрямляет зигзаг в линию (получаем RR), потом малый левый вокруг узла.
    Node* bigRotateLeft(Node* node) {
        if (trace_) std::cout << "    большой левый поворот вокруг " << node->data << ":\n";
        node->right = smallRotateRight(node->right);
        return smallRotateLeft(node);
    }

    /*
       БАЛАНСИРОВКА узла — 4 случая.
       Смотрим баланс узла и баланс его "тяжёлого" ребёнка:

       1) LL: перевес слева, у левого ребёнка тоже слева (или поровну)
              -> МАЛЫЙ ПРАВЫЙ поворот вокруг узла.

                3                    2
               /                    / \
              2        ->          1   3
             /
            1

       2) RR: перевес справа, у правого ребёнка тоже справа (или поровну)
              -> МАЛЫЙ ЛЕВЫЙ поворот вокруг узла.

            1                        2
             \                      / \
              2        ->          1   3
               \
                3

       3) LR: перевес слева, но у левого ребёнка — справа ("зигзаг")
              -> БОЛЬШОЙ ПРАВЫЙ поворот: малый левый вокруг левого ребёнка
                 (получаем LL), потом малый правый вокруг узла.

              3               3                2
             /               /                / \
            1       ->      2        ->      1   3
             \             /
              2           1

       4) RL: зеркально LR
              -> БОЛЬШОЙ ЛЕВЫЙ поворот: малый правый вокруг правого ребёнка
                 (получаем RR), потом малый левый вокруг узла.

            1             1                    2
             \             \                  / \
              3     ->      2        ->      1   3
             /               \
            2                 3

       Почему "зигзаг" нельзя одним малым поворотом: сделаем малый правый
       вокруг 3 в случае LR — получится 1 с правым ребёнком 3, у которого
       левый 2, то есть зеркальный зигзаг RL. Перевес просто переедет
       на другую сторону.
    */
    Node* rebalance(Node* node) {
        updateHeight(node);
        int balance = balanceFactor(node);

        if (balance > 1) {                                                   // перевес СЛЕВА
            if (balanceFactor(node->left) < 0) return bigRotateRight(node);  // LR: зигзаг
            return smallRotateRight(node);                                   // LL
        }

        if (balance < -1) {                                                  // перевес СПРАВА
            if (balanceFactor(node->right) > 0) return bigRotateLeft(node);  // RL: зигзаг
            return smallRotateLeft(node);                                    // RR
        }

        return node;                                    // баланс -1, 0, +1 — всё хорошо
    }

    // ---------------------------------------------------------------
    // РЕКУРСИВНЫЕ ВСТАВКА И УДАЛЕНИЕ
    // ---------------------------------------------------------------
    // Обе функции получают корень поддерева и возвращают НОВЫЙ корень
    // этого поддерева (после поворотов он мог смениться). Поэтому вызовы
    // выглядят как node->left = insertRec(node->left, ...).

    // insert и remove заранее проверяют contains, поэтому сюда приходят
    // только значения, которых нет (insertRec) или которые есть (removeRec).

    Node* insertRec(Node* node, const T& value) {
        // Дошли до пустого места — здесь и будет новый узел (как в BST)
        if (!node) return new Node(value);

        if (value < node->data) {
            node->left = insertRec(node->left, value);
        } else {
            node->right = insertRec(node->right, value);
        }

        // Обратный путь: высота могла вырасти — проверяем и чиним баланс
        return rebalance(node);
    }

    Node* removeRec(Node* node, const T& value) {
        if (value < node->data) {
            node->left = removeRec(node->left, value);
        } else if (node->data < value) {
            node->right = removeRec(node->right, value);
        } else {
            // 0 или 1 ребёнок: ставим ребёнка на место узла (как в BST)
            if (!node->left || !node->right) {
                Node* child = node->left ? node->left : node->right;
                delete node;
                return child;  // поддерево ребёнка уже сбалансировано
            }

            // 2 ребёнка: копируем преемника (минимум правого поддерева)
            // и удаляем преемника из правого поддерева
            Node* successor = node->right;
            while (successor->left) successor = successor->left;
            node->data = successor->data;
            node->right = removeRec(node->right, successor->data);
        }

        // Обратный путь: высота могла уменьшиться — проверяем и чиним баланс
        return rebalance(node);
    }

    // ---------------------------------------------------------------
    // ВСПОМОГАТЕЛЬНОЕ
    // ---------------------------------------------------------------

    void clearRecursive(Node* node) {
        if (!node) return;
        clearRecursive(node->left);
        clearRecursive(node->right);
        delete node;
    }

    void inOrderRec(Node* node, std::vector<T>& result) const {
        if (!node) return;
        inOrderRec(node->left, result);
        result.push_back(node->data);
        inOrderRec(node->right, result);
    }

    void preOrderRec(Node* node, std::vector<T>& result) const {
        if (!node) return;
        result.push_back(node->data);
        preOrderRec(node->left, result);
        preOrderRec(node->right, result);
    }

    // Печать дерева "лёжа на боку": корень слева, правое поддерево сверху.
    // В скобках — баланс узла.
    void printRec(Node* node, int depth) const {
        if (!node) return;
        printRec(node->right, depth + 1);
        for (int i = 0; i < depth; ++i) std::cout << "        ";
        std::cout << node->data << " (" << balanceFactor(node) << ")\n";
        printRec(node->left, depth + 1);
    }

    // Проверка всего дерева. Возвращает настоящую высоту поддерева
    // или -1, если что-то нарушено:
    //   * правило BST: все значения строго между low и high;
    //   * правило AVL: |баланс| <= 1;
    //   * сохранённая height совпадает с настоящей.
    int checkRec(Node* node, const T* low, const T* high) const {
        if (!node) return 0;
        if (low && !(*low < node->data)) return -1;
        if (high && !(node->data < *high)) return -1;

        int leftHeight = checkRec(node->left, low, &node->data);
        int rightHeight = checkRec(node->right, &node->data, high);
        if (leftHeight < 0 || rightHeight < 0) return -1;
        if (std::abs(leftHeight - rightHeight) > 1) return -1;

        int realHeight = 1 + std::max(leftHeight, rightHeight);
        if (realHeight != node->height) return -1;
        return realHeight;
    }

    // Поиск узла по значению (как в BST). nullptr, если такого значения нет.
    Node* findNode(const T& value) const {
        Node* current = root_;
        while (current) {
            if (value < current->data) {
                current = current->left;
            } else if (current->data < value) {
                current = current->right;
            } else {
                return current;
            }
        }
        return nullptr;
    }

public:
    // ---------------------------------------------------------------
    // КОНСТРУКТОРЫ
    // ---------------------------------------------------------------
    // AVLTree<int> a;              — пустое дерево
    // AVLTree<int> b{1, 2, 3};     — сразу с элементами: каждый вставляется
    //                                через insert, со всеми поворотами
    AVLTree() : root_(nullptr), size_(0), trace_(false) {}

    AVLTree(std::initializer_list<T> values) : root_(nullptr), size_(0), trace_(false) {
        for (const T& v : values) insert(v);
    }

    ~AVLTree() {
        clearRecursive(root_);
    }

    // Копирование запрещено: две копии указывали бы на одни и те же узлы
    AVLTree(const AVLTree&) = delete;
    AVLTree& operator=(const AVLTree&) = delete;

    size_t size() const { return size_; }
    bool empty() const { return size_ == 0; }
    int height() const { return height(root_); }

    void setTrace(bool on) { trace_ = on; }

    // ---------------------------------------------------------------
    // ПОИСК — ровно как в BST: балансировка нужна только чтобы путь
    // от корня был коротким, сам алгоритм не меняется.
    // ---------------------------------------------------------------
    bool contains(const T& value) const {
        return findNode(value) != nullptr;
    }

    // ---------------------------------------------------------------
    // ДЕТИ УЗЛА — чтобы после вставки/удаления видеть, кто чей ребёнок.
    // ---------------------------------------------------------------
    // Пример: вставили 1, 2, 3 -> поворот -> printChildren(2) печатает
    //   2 (корень): левый ребёнок 1, правый ребёнок 3
    void printChildren(const T& value) const {
        Node* node = findNode(value);
        std::cout << "  " << value;
        if (!node) {
            std::cout << ": такого числа в дереве нет\n";
            return;
        }
        if (node == root_) std::cout << " (корень)";

        std::cout << ": левый ребёнок ";
        if (node->left) std::cout << node->left->data;
        else std::cout << "нет";

        std::cout << ", правый ребёнок ";
        if (node->right) std::cout << node->right->data;
        else std::cout << "нет";
        std::cout << "\n";
    }

    // ---------------------------------------------------------------
    // ДОБАВЛЕНИЕ. Возвращает false, если такое значение уже есть.
    // ---------------------------------------------------------------
    bool insert(const T& value) {
        if (contains(value)) return false;  // дубликат — дерево не трогаем
        if (trace_) std::cout << "  insert " << value << "\n";
        root_ = insertRec(root_, value);
        ++size_;
        return true;
    }

    // ---------------------------------------------------------------
    // УДАЛЕНИЕ. Возвращает true, если значение было и удалено.
    // ---------------------------------------------------------------
    bool remove(const T& value) {
        if (!contains(value)) return false;  // нечего удалять
        if (trace_) std::cout << "  remove " << value << "\n";
        root_ = removeRec(root_, value);
        --size_;
        return true;
    }

    // Симметричный обход: значения по возрастанию
    std::vector<T> inOrder() const {
        std::vector<T> result;
        inOrderRec(root_, result);
        return result;
    }

    // Прямой обход (корень -> лево -> право): по нему видно ФОРМУ дерева,
    // поэтому тесты проверяют повороты через него
    std::vector<T> preOrder() const {
        std::vector<T> result;
        preOrderRec(root_, result);
        return result;
    }

    // true, если выполняются правило BST, правило AVL и все высоты верны
    bool isValid() const {
        return checkRec(root_, nullptr, nullptr) >= 0;
    }

    void print() const {
        if (!root_) {
            std::cout << "    (дерево пустое)\n";
            return;
        }
        printRec(root_, 1);
    }
};
