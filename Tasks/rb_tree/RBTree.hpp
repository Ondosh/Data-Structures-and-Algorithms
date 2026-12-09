#pragma once

#include <iostream>
#include <vector>
#include <initializer_list>

// =========================================================================
// КРАСНО-ЧЁРНОЕ ДЕРЕВО
// =========================================================================
//
// Это бинарное дерево поиска (BST) из Tasks/bst — "слева меньше, справа
// больше", — которое балансирует себя с помощью ЦВЕТОВ узлов.
//
// У каждого узла есть цвет: красный или чёрный. Пустые места (nullptr)
// считаются чёрными листьями. Правила:
//
//   1) каждый узел красный или чёрный;
//   2) корень чёрный;
//   3) у красного узла оба ребёнка чёрные (два красных подряд нельзя);
//   4) на любом пути от узла вниз до пустого места одинаковое число
//      чёрных узлов ("чёрная высота").
//
// Почему этого хватает для баланса: по правилу 4 все пути содержат
// одинаково чёрных узлов, а по правилу 3 красных на пути не больше,
// чем чёрных. Значит, самый длинный путь не более чем в 2 раза длиннее
// самого короткого, и высота <= 2 * log2(n + 1). Поиск, вставка и
// удаление — O(log n).
//
// Сравнение с AVL: AVL держит баланс строже (разница высот <= 1), поэтому
// поиск в нём чуть быстрее. Красно-чёрное дерево допускает перекос до 2 раз,
// зато при вставке и удалении делает меньше поворотов (не больше 2 при
// вставке и 3 при удалении) — чаще обходится одной перекраской.
// Так устроены std::map и std::set.
//
// Как чинится дерево:
//   * вставка: новый узел красный (чёрную высоту он не меняет), но может
//     встать под красного отца — это нарушение правила 3. Чинит fixInsert;
//   * удаление: если убрали чёрный узел, на одном пути стало меньше чёрных —
//     нарушение правила 4. Чинит fixRemove.
// Оба исправления описаны у функций ниже.
//
// Узлы хранят указатель на родителя: при исправлении нужно подниматься
// вверх и смотреть на деда, дядю и брата узла.
//
// setTrace(true) печатает каждый шаг исправления.

template <typename T>
class RBTree {
private:
    enum Color { RED, BLACK };

    struct Node {
        T data;
        Color color;
        Node* left;
        Node* right;
        Node* parent;

        Node(const T& value, Color c, Node* p)
            : data(value), color(c), left(nullptr), right(nullptr), parent(p) {}
    };

    Node* root_;   // корень (nullptr, если дерево пустое)
    size_t size_;  // количество узлов
    bool trace_;   // печатать ли шаги исправления

    // ---------------------------------------------------------------
    // ЦВЕТ
    // ---------------------------------------------------------------

    // Пустое место (nullptr) считается чёрным
    static bool isRed(Node* node) { return node && node->color == RED; }

    static const char* colorName(Node* node) { return isRed(node) ? "К" : "Ч"; }

    // ---------------------------------------------------------------
    // ПОВОРОТЫ — те же, что в AVL, но с указателями на родителя.
    // Поворот меняет форму, но сохраняет правило BST.
    // ---------------------------------------------------------------

    /*
       ЛЕВЫЙ ПОВОРОТ вокруг x:

            x                        y
           / \                      / \
          A   y        ->          x   C
             / \                  / \
            B   C                A   B

       y поднимается на место x, x опускается влево.
       B был левым ребёнком y — становится правым ребёнком x.
    */
    void rotateLeft(Node* x) {
        Node* y = x->right;

        x->right = y->left;                    // B переходит к x
        if (y->left) y->left->parent = x;

        replaceInParent(x, y);                 // y встаёт на место x

        y->left = x;                           // x — левый ребёнок y
        x->parent = y;

        if (trace_) std::cout << "      левый поворот вокруг " << x->data
                              << ": наверх поднялся " << y->data << "\n";
    }

    /*
       ПРАВЫЙ ПОВОРОТ вокруг x — зеркально:

              x                    y
             / \                  / \
            y   C      ->        A   x
           / \                      / \
          A   B                    B   C
    */
    void rotateRight(Node* x) {
        Node* y = x->left;

        x->left = y->right;                    // B переходит к x
        if (y->right) y->right->parent = x;

        replaceInParent(x, y);                 // y встаёт на место x

        y->right = x;                          // x — правый ребёнок y
        x->parent = y;

        if (trace_) std::cout << "      правый поворот вокруг " << x->data
                              << ": наверх поднялся " << y->data << "\n";
    }

    // Ставит узел v на место узла u: родитель u теперь указывает на v.
    // v может быть nullptr.
    void replaceInParent(Node* u, Node* v) {
        if (!u->parent) {
            root_ = v;                         // u был корнем
        } else if (u == u->parent->left) {
            u->parent->left = v;
        } else {
            u->parent->right = v;
        }
        if (v) v->parent = u->parent;
    }

    // ---------------------------------------------------------------
    // ИСПРАВЛЕНИЕ ПОСЛЕ ВСТАВКИ
    // ---------------------------------------------------------------
    /*
       Новый узел z красный. Если его отец P чёрный — всё в порядке.
       Если P красный — два красных подряд, чиним. Смотрим на ДЯДЮ U
       (брата отца) и ДЕДА G (он точно чёрный: у красного P не может
       быть красного родителя).

       Случай 1: дядя КРАСНЫЙ -> перекраска.
                 P и U чёрные, G красный. Чёрная высота не меняется.
                 Но теперь красным стал G — проблема могла переехать
                 выше, продолжаем с G.

                G(Ч)                    G(К)    <- дальше проверяем G
               /    \                  /    \
            P(К)    U(К)    ->      P(Ч)    U(Ч)
            /                       /
         z(К)                    z(К)

       Случай 2: дядя ЧЁРНЫЙ, z — "внутренний" внук (зигзаг: P слева
                 от G, а z справа от P, или зеркально).
                 Поворот вокруг P превращает зигзаг в линию -> случай 3.

                G(Ч)                    G(Ч)
               /                       /
            P(К)          ->        z(К)        (теперь z и P поменялись
               \                    /            ролями — это случай 3)
               z(К)              P(К)

       Случай 3: дядя ЧЁРНЫЙ, z — "внешний" внук (линия: P слева от G
                 и z слева от P, или зеркально).
                 Поворот вокруг G + перекраска: P чёрный, G красный.
                 После этого всё исправлено.

                  G(Ч)                  P(Ч)
                 /                     /    \
              P(К)          ->      z(К)    G(К)
              /
           z(К)
    */
    void fixInsert(Node* z) {
        while (z != root_ && isRed(z->parent)) {
            Node* parent = z->parent;
            Node* grand = parent->parent;   // есть: красный отец не может быть корнем

            if (parent == grand->left) {
                Node* uncle = grand->right;

                if (isRed(uncle)) {                                   // случай 1
                    if (trace_) std::cout << "    отец " << parent->data << " и дядя "
                                          << uncle->data << " красные -> перекраска, "
                                          << "дед " << grand->data << " стал красным\n";
                    parent->color = BLACK;
                    uncle->color = BLACK;
                    grand->color = RED;
                    z = grand;                                        // проверяем выше
                    continue;
                }

                if (z == parent->right) {                             // случай 2: зигзаг
                    if (trace_) std::cout << "    зигзаг (дядя чёрный) -> поворот вокруг отца "
                                          << parent->data << "\n";
                    rotateLeft(parent);
                    z = parent;
                    parent = z->parent;
                }

                if (trace_) std::cout << "    линия (дядя чёрный) -> поворот вокруг деда "  // случай 3
                                      << grand->data << " и перекраска\n";
                parent->color = BLACK;
                grand->color = RED;
                rotateRight(grand);
            } else {                                                  // всё зеркально
                Node* uncle = grand->left;

                if (isRed(uncle)) {                                   // случай 1
                    if (trace_) std::cout << "    отец " << parent->data << " и дядя "
                                          << uncle->data << " красные -> перекраска, "
                                          << "дед " << grand->data << " стал красным\n";
                    parent->color = BLACK;
                    uncle->color = BLACK;
                    grand->color = RED;
                    z = grand;
                    continue;
                }

                if (z == parent->left) {                              // случай 2: зигзаг
                    if (trace_) std::cout << "    зигзаг (дядя чёрный) -> поворот вокруг отца "
                                          << parent->data << "\n";
                    rotateRight(parent);
                    z = parent;
                    parent = z->parent;
                }

                if (trace_) std::cout << "    линия (дядя чёрный) -> поворот вокруг деда "  // случай 3
                                      << grand->data << " и перекраска\n";
                parent->color = BLACK;
                grand->color = RED;
                rotateLeft(grand);
            }
        }

        if (isRed(root_)) {
            if (trace_) std::cout << "    корень " << root_->data << " перекрашен в чёрный\n";
            root_->color = BLACK;                                     // правило 2
        }
    }

    // ---------------------------------------------------------------
    // ИСПРАВЛЕНИЕ ПОСЛЕ УДАЛЕНИЯ
    // ---------------------------------------------------------------
    /*
       Удалили чёрный узел, и на его место встал x (может быть nullptr).
       На пути через x стало на один чёрный меньше. Говорят, что x —
       "дважды чёрный": ему не хватает одной чёрной единицы.
       Смотрим на БРАТА S (второго ребёнка отца P).

       Случай 1: брат КРАСНЫЙ.
                 Поворот вокруг P, S чёрный, P красный. Теперь у x
                 чёрный брат — переходим к случаям 2-4.

       Случай 2: брат ЧЁРНЫЙ, оба его ребёнка ЧЁРНЫЕ.
                 Брата перекрашиваем в красный: у него тоже стало на один
                 чёрный меньше, ветки уравнялись. Нехватка переехала
                 на отца P — продолжаем с P (если P красный — просто
                 делаем его чёрным, и готово).

       Случай 3: брат ЧЁРНЫЙ, его БЛИЖНИЙ к x ребёнок красный,
                 дальний — чёрный.
                 Поворот вокруг брата + перекраска: красным становится
                 дальний ребёнок нового брата -> случай 4.

       Случай 4: брат ЧЁРНЫЙ, его ДАЛЬНИЙ от x ребёнок красный.
                 Поворот вокруг P. Брат получает цвет P, P и дальний
                 ребёнок — чёрные. На пути через x добавился чёрный
                 узел (P) — нехватка закрыта. Готово.

       ("Ближний" — тот ребёнок брата, что ближе к x: если x слева,
        ближний — левый ребёнок брата, дальний — правый.)
    */
    void fixRemove(Node* x, Node* parent) {
        while (x != root_ && !isRed(x)) {
            if (x == parent->left) {
                Node* sibling = parent->right;   // есть: у x не хватает чёрного, значит, у брата он есть

                if (isRed(sibling)) {                                          // случай 1
                    if (trace_) std::cout << "    брат " << sibling->data << " красный -> "
                                          << "поворот вокруг отца " << parent->data << "\n";
                    sibling->color = BLACK;
                    parent->color = RED;
                    rotateLeft(parent);
                    sibling = parent->right;
                }

                if (!isRed(sibling->left) && !isRed(sibling->right)) {         // случай 2
                    if (trace_) std::cout << "    у брата " << sibling->data << " дети чёрные -> "
                                          << "брат красный, нехватка переходит к отцу "
                                          << parent->data << "\n";
                    sibling->color = RED;
                    x = parent;
                    parent = x->parent;
                } else {
                    if (!isRed(sibling->right)) {                              // случай 3
                        if (trace_) std::cout << "    у брата " << sibling->data
                                              << " красный только ближний ребёнок -> "
                                              << "поворот вокруг брата\n";
                        sibling->left->color = BLACK;
                        sibling->color = RED;
                        rotateRight(sibling);
                        sibling = parent->right;
                    }
                    if (trace_) std::cout << "    у брата " << sibling->data          // случай 4
                                          << " дальний ребёнок красный -> поворот вокруг отца "
                                          << parent->data << " и перекраска\n";
                    sibling->color = parent->color;
                    parent->color = BLACK;
                    sibling->right->color = BLACK;
                    rotateLeft(parent);
                    x = root_;                                                 // готово
                    parent = nullptr;
                }
            } else {                                                           // всё зеркально
                Node* sibling = parent->left;

                if (isRed(sibling)) {                                          // случай 1
                    if (trace_) std::cout << "    брат " << sibling->data << " красный -> "
                                          << "поворот вокруг отца " << parent->data << "\n";
                    sibling->color = BLACK;
                    parent->color = RED;
                    rotateRight(parent);
                    sibling = parent->left;
                }

                if (!isRed(sibling->left) && !isRed(sibling->right)) {         // случай 2
                    if (trace_) std::cout << "    у брата " << sibling->data << " дети чёрные -> "
                                          << "брат красный, нехватка переходит к отцу "
                                          << parent->data << "\n";
                    sibling->color = RED;
                    x = parent;
                    parent = x->parent;
                } else {
                    if (!isRed(sibling->left)) {                               // случай 3
                        if (trace_) std::cout << "    у брата " << sibling->data
                                              << " красный только ближний ребёнок -> "
                                              << "поворот вокруг брата\n";
                        sibling->right->color = BLACK;
                        sibling->color = RED;
                        rotateLeft(sibling);
                        sibling = parent->left;
                    }
                    if (trace_) std::cout << "    у брата " << sibling->data          // случай 4
                                          << " дальний ребёнок красный -> поворот вокруг отца "
                                          << parent->data << " и перекраска\n";
                    sibling->color = parent->color;
                    parent->color = BLACK;
                    sibling->left->color = BLACK;
                    rotateRight(parent);
                    x = root_;
                    parent = nullptr;
                }
            }
        }

        if (x && isRed(x)) {
            if (trace_) std::cout << "    " << x->data << " перекрашен в чёрный\n";
        }
        if (x) x->color = BLACK;   // красный "дважды чёрный" просто становится чёрным
    }

    // ---------------------------------------------------------------
    // ВСПОМОГАТЕЛЬНОЕ
    // ---------------------------------------------------------------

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

    // Печать "лёжа на боку": корень слева, правое поддерево сверху.
    // После числа — цвет: К — красный, Ч — чёрный.
    void printRec(Node* node, int depth) const {
        if (!node) return;
        printRec(node->right, depth + 1);
        for (int i = 0; i < depth; ++i) std::cout << "        ";
        std::cout << node->data << " " << colorName(node) << "\n";
        printRec(node->left, depth + 1);
    }

    // Проверка всех правил. Возвращает чёрную высоту поддерева
    // или -1, если что-то нарушено.
    int checkRec(Node* node, Node* parent, const T* low, const T* high) const {
        if (!node) return 1;                                     // пустое место — чёрный лист
        if (node->parent != parent) return -1;                   // указатель на родителя
        if (low && !(*low < node->data)) return -1;              // правило BST
        if (high && !(node->data < *high)) return -1;
        if (isRed(node) && (isRed(node->left) || isRed(node->right))) return -1;  // правило 3

        int leftBlack = checkRec(node->left, node, low, &node->data);
        int rightBlack = checkRec(node->right, node, &node->data, high);
        if (leftBlack < 0 || rightBlack < 0 || leftBlack != rightBlack) return -1; // правило 4

        return leftBlack + (isRed(node) ? 0 : 1);
    }

    int heightRec(Node* node) const {
        if (!node) return 0;
        int l = heightRec(node->left);
        int r = heightRec(node->right);
        return 1 + (l > r ? l : r);
    }

public:
    // ---------------------------------------------------------------
    // КОНСТРУКТОРЫ
    // ---------------------------------------------------------------
    // RBTree<int> a;              — пустое дерево
    // RBTree<int> b{10, 20, 30};  — сразу с элементами (каждый через insert)
    RBTree() : root_(nullptr), size_(0), trace_(false) {}

    RBTree(std::initializer_list<T> values) : root_(nullptr), size_(0), trace_(false) {
        for (const T& v : values) insert(v);
    }

    ~RBTree() {
        clearRecursive(root_);
    }

    // Копирование запрещено: две копии указывали бы на одни и те же узлы
    RBTree(const RBTree&) = delete;
    RBTree& operator=(const RBTree&) = delete;

    size_t size() const { return size_; }
    bool empty() const { return size_ == 0; }
    int height() const { return heightRec(root_); }

    void setTrace(bool on) { trace_ = on; }

    // ---------------------------------------------------------------
    // ПОИСК — как в BST: цвета нужны только для баланса
    // ---------------------------------------------------------------
    bool contains(const T& value) const {
        return findNode(value) != nullptr;
    }

    // ---------------------------------------------------------------
    // ДОБАВЛЕНИЕ
    // ---------------------------------------------------------------
    // 1) вставка как в BST: спуск до пустого места;
    // 2) новый узел КРАСНЫЙ — он не меняет чёрную высоту (правило 4);
    // 3) fixInsert чинит возможное "красный под красным" (правило 3).
    // Возвращает false, если такое значение уже есть.
    bool insert(const T& value) {
        if (contains(value)) return false;
        if (trace_) std::cout << "  insert " << value << "\n";

        Node* parent = nullptr;
        Node* current = root_;
        while (current) {
            parent = current;
            current = (value < current->data) ? current->left : current->right;
        }

        Node* node = new Node(value, RED, parent);
        if (!parent) {
            root_ = node;
        } else if (value < parent->data) {
            parent->left = node;
        } else {
            parent->right = node;
        }
        ++size_;

        fixInsert(node);
        return true;
    }

    // ---------------------------------------------------------------
    // УДАЛЕНИЕ
    // ---------------------------------------------------------------
    // 1) если у узла два ребёнка — копируем в него преемника (минимум
    //    правого поддерева) и удаляем уже узел преемника (как в BST).
    //    Так удаляемый узел всегда имеет не больше одного ребёнка;
    // 2) ставим ребёнка на место удаляемого узла;
    // 3) если удалённый узел был КРАСНЫМ — правила не нарушены, готово;
    //    если ЧЁРНЫМ, а ребёнок красный — красим ребёнка в чёрный, готово;
    //    если ЧЁРНЫМ, а ребёнка нет (или он чёрный) — fixRemove.
    // Возвращает true, если значение было и удалено.
    bool remove(const T& value) {
        Node* z = findNode(value);
        if (!z) return false;
        if (trace_) std::cout << "  remove " << value << "\n";

        if (z->left && z->right) {
            Node* successor = z->right;
            while (successor->left) successor = successor->left;
            if (trace_) std::cout << "    два ребёнка -> копируем преемника " << successor->data
                                  << " и удаляем его узел\n";
            z->data = successor->data;
            z = successor;
        }

        Node* child = z->left ? z->left : z->right;   // может быть nullptr
        Node* parent = z->parent;
        replaceInParent(z, child);

        if (z->color == BLACK) {
            if (isRed(child)) {
                if (trace_) std::cout << "    удалили чёрный узел, его красный ребёнок "
                                      << child->data << " стал чёрным\n";
                child->color = BLACK;
            } else {
                if (trace_) std::cout << "    удалили чёрный узел без красного ребёнка "
                                      << "-> не хватает чёрного, исправляем\n";
                fixRemove(child, parent);
            }
        } else if (trace_) {
            std::cout << "    удалили красный узел -> правила не нарушены\n";
        }

        delete z;
        --size_;
        return true;
    }

    // ---------------------------------------------------------------
    // ДЕТИ УЗЛА — чтобы после вставки/удаления видеть, кто чей ребёнок
    // и какого цвета.
    //   20 Ч (корень): левый ребёнок 10 Ч, правый ребёнок 30 Ч
    // ---------------------------------------------------------------
    void printChildren(const T& value) const {
        Node* node = findNode(value);
        std::cout << "  " << value;
        if (!node) {
            std::cout << ": такого числа в дереве нет\n";
            return;
        }
        std::cout << " " << colorName(node);
        if (node == root_) std::cout << " (корень)";

        std::cout << ": левый ребёнок ";
        if (node->left) std::cout << node->left->data << " " << colorName(node->left);
        else std::cout << "нет";

        std::cout << ", правый ребёнок ";
        if (node->right) std::cout << node->right->data << " " << colorName(node->right);
        else std::cout << "нет";
        std::cout << "\n";
    }

    // Симметричный обход: значения по возрастанию
    std::vector<T> inOrder() const {
        std::vector<T> result;
        inOrderRec(root_, result);
        return result;
    }

    // true, если выполняются правило BST, все 4 правила красно-чёрного
    // дерева и указатели на родителей верны
    bool isValid() const {
        if (isRed(root_)) return false;   // правило 2
        return checkRec(root_, nullptr, nullptr, nullptr) > 0;
    }

    void print() const {
        if (!root_) {
            std::cout << "    (дерево пустое)\n";
            return;
        }
        printRec(root_, 1);
    }
};
