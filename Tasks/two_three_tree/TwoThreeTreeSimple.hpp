#pragma once

#include <iostream>
#include <vector>
#include <initializer_list>

// =========================================================================
// 2-3 ДЕРЕВО — ПРОСТАЯ ВЕРСИЯ (узел из отдельных полей, без векторов)
// =========================================================================
//
// То же дерево, что в TwoThreeTree.hpp, но узел хранит ключи и сыновей
// в отдельных полях:
//
//   2-узел [key1]:          left (< key1), right (> key1); middle = nullptr
//   3-узел [key1 | key2]:   left (< key1), middle (между), right (> key2)
//
// Правила, деление, заимствование и слияние — те же самые
// (см. комментарий в TwoThreeTree.hpp). Разница только в коде:
//   + узел и поиск читаются проще — как в обычном BST;
//   - при вставке и удалении каждый случай расписан отдельно:
//     сын слева, в середине или справа; родитель 2-узел или 3-узел.
//
// Ключ сравнивается через == и <.
//
// setTrace(true) печатает каждый шаг.

template <typename T>
class TwoThreeTreeSimple {
private:
    struct Node {
        T key1, key2;     // ключи; key2 имеет смысл только при keyCount == 2
        int keyCount;     // 1 или 2 (на время удаления — 0)
        Node* left;       // < key1
        Node* middle;     // между key1 и key2 — только у 3-узла
        Node* right;      // > key1 у 2-узла, > key2 у 3-узла

        explicit Node(const T& key)
            : key1(key), key2(), keyCount(1), left(nullptr), middle(nullptr), right(nullptr) {}

        // У листа нет сыновей. Достаточно проверить left:
        // у внутреннего узла он есть всегда.
        bool isLeaf() const { return left == nullptr; }
    };

    // Результат вставки в поддерево: разделился ли его корень.
    // Если да — левая половина осталась в старом узле, up нужно
    // поднять к родителю, right — новый правый узел.
    struct Split {
        bool happened;
        T up;
        Node* right;
    };

    Node* root_;   // корень (nullptr, если дерево пустое)
    size_t size_;  // количество ключей
    bool trace_;   // печатать ли шаги

    // ---------------------------------------------------------------
    // ВСПОМОГАТЕЛЬНОЕ
    // ---------------------------------------------------------------

    // Узел в виде текста: [10], [10 | 20] или [] (опустевший)
    static void printNode(Node* node) {
        std::cout << "[";
        if (node->keyCount >= 1) std::cout << node->key1;
        if (node->keyCount == 2) std::cout << " | " << node->key2;
        std::cout << "]";
    }

    // Есть ли value среди ключей узла
    static bool has(Node* node, const T& value) {
        return value == node->key1 || (node->keyCount == 2 && value == node->key2);
    }

    // В какого сына идти за value
    static Node* childFor(Node* node, const T& value) {
        if (value < node->key1) return node->left;
        if (node->keyCount == 1) return node->right;
        if (value < node->key2) return node->middle;
        return node->right;
    }

    // Узел, в котором лежит value, или nullptr
    Node* findNode(const T& value) const {
        Node* cur = root_;
        while (cur) {
            if (has(cur, value)) return cur;
            if (cur->isLeaf()) return nullptr;
            cur = childFor(cur, value);
        }
        return nullptr;
    }

    // Сыновья узла по порядку слева направо (для печати)
    static std::vector<Node*> children(Node* node) {
        if (node->isLeaf()) return {};
        if (node->keyCount == 1) return {node->left, node->right};
        return {node->left, node->middle, node->right};
    }

    static void clearRecursive(Node* node) {
        if (!node) return;
        clearRecursive(node->left);
        clearRecursive(node->middle);
        clearRecursive(node->right);
        delete node;
    }

    // ---------------------------------------------------------------
    // ВСТАВКА
    // ---------------------------------------------------------------
    //
    // Ключ всегда кладём в лист. Если места нет (лист — 3-узел), получается
    // 3 ключа a < b < c: узел делится на [a] и [c], b уходит к родителю.
    // Родитель забирает b к себе; если у него тоже не было места — делится
    // так же, и так до корня.

    // Деление: в узле оказались 3 ключа a < b < c и 4 сына c0..c3
    // (у листа все сыновья nullptr). Старый узел становится [a] с сыновьями
    // c0, c1, новый узел — [c] с сыновьями c2, c3, а b отдаём наверх.
    Split splitNode(Node* node, T a, T b, T c,
                    Node* c0, Node* c1, Node* c2, Node* c3) {
        if (trace_)
            std::cout << "    [" << a << " | " << b << " | " << c << "] переполнен: " << b
                      << " идёт вверх, узел делится на [" << a << "] и [" << c << "]\n";

        node->key1 = a;
        node->keyCount = 1;
        node->left = c0;
        node->middle = nullptr;
        node->right = c1;

        Node* right = new Node(c);
        right->left = c2;
        right->right = c3;

        return {true, b, right};
    }

    Split insertRec(Node* node, const T& value) {
        // ---------- ЛИСТ ----------
        if (node->isLeaf()) {
            // Лист — 2-узел: есть место, просто дописываем второй ключ
            if (node->keyCount == 1) {
                if (value < node->key1) {
                    node->key2 = node->key1;
                    node->key1 = value;
                } else {
                    node->key2 = value;
                }
                node->keyCount = 2;
                if (trace_) {
                    std::cout << "    кладём " << value << " в лист -> ";
                    printNode(node);
                    std::cout << "\n";
                }
                return {false, T(), nullptr};
            }

            // Лист — 3-узел: места нет. Раскладываем 3 ключа по возрастанию
            T a, b, c;
            if (value < node->key1)      { a = value;      b = node->key1; c = node->key2; }
            else if (value < node->key2) { a = node->key1; b = value;      c = node->key2; }
            else                         { a = node->key1; b = node->key2; c = value; }

            if (trace_)
                std::cout << "    кладём " << value << " в лист -> [" << a << " | " << b
                          << " | " << c << "]\n";
            return splitNode(node, a, b, c, nullptr, nullptr, nullptr, nullptr);
        }

        // ---------- ВНУТРЕННИЙ УЗЕЛ ----------
        Node* child = childFor(node, value);
        Split s = insertRec(child, value);
        if (!s.happened) return {false, T(), nullptr};

        // Сын разделился на child (левая половина) и s.right (правая),
        // ключ s.up нужно взять к себе.

        // Узел — 2-узел: есть место, становится 3-узлом
        if (node->keyCount == 1) {
            if (child == node->left) {
                // [K]: left, right  ->  [up | K]: left, s.right, right
                node->key2 = node->key1;
                node->key1 = s.up;
                node->middle = s.right;
            } else {
                // [K]: left, right  ->  [K | up]: left, right, s.right
                node->key2 = s.up;
                node->middle = child;
                node->right = s.right;
            }
            node->keyCount = 2;
            if (trace_) {
                std::cout << "    " << s.up << " поднялся в родителя -> ";
                printNode(node);
                std::cout << "\n";
            }
            return {false, T(), nullptr};
        }

        // Узел — 3-узел: места нет. 3 ключа и 4 сына по порядку,
        // в зависимости от того, какой сын разделился
        T a, b, c;
        Node *c0, *c1, *c2, *c3;
        if (child == node->left) {
            a = s.up;       b = node->key1; c = node->key2;
            c0 = node->left; c1 = s.right; c2 = node->middle; c3 = node->right;
        } else if (child == node->middle) {
            a = node->key1; b = s.up;       c = node->key2;
            c0 = node->left; c1 = node->middle; c2 = s.right; c3 = node->right;
        } else {
            a = node->key1; b = node->key2; c = s.up;
            c0 = node->left; c1 = node->middle; c2 = node->right; c3 = s.right;
        }
        if (trace_)
            std::cout << "    " << s.up << " поднялся в родителя -> [" << a << " | " << b
                      << " | " << c << "]\n";
        return splitNode(node, a, b, c, c0, c1, c2, c3);
    }

    // ---------------------------------------------------------------
    // УДАЛЕНИЕ
    // ---------------------------------------------------------------
    //
    // Удаляем всегда из листа (ключ во внутреннем узле заменяем преемником).
    // Если узел опустел (keyCount == 0), его чинит родитель в fixEmpty.
    // У опустевшего внутреннего узла остаётся ровно один сын — он лежит в left.
    //
    // Четыре операции починки. E — пустой узел, P — ключ родителя между
    // E и его братом.

    /* Заимствование у левого брата L = [x | y]:

              [ P ]                [ y ]
             /     \      ->      /     \
         [x | y]   [ ]          [x]     [P]

       Крайний правый сын L переходит к E крайним левым. */
    void borrowFromLeft(Node* L, T& P, Node* E) {
        if (trace_) {
            std::cout << "    заимствование у левого брата ";
            printNode(L);
            std::cout << ": " << P << " опускается, " << L->key2 << " поднимается\n";
        }
        E->key1 = P;
        E->keyCount = 1;
        E->right = E->left;     // единственный сын E уходит направо
        E->left = L->right;     // крайний правый сын брата -> к E налево

        P = L->key2;

        L->keyCount = 1;        // L = [x], сыновья left, middle -> left, right
        L->right = L->middle;
        L->middle = nullptr;
    }

    /* Заимствование у правого брата R = [x | y]:

            [ P ]                  [ x ]
           /     \       ->       /     \
         [ ]   [x | y]          [P]     [y]

       Крайний левый сын R переходит к E крайним правым. */
    void borrowFromRight(Node* E, T& P, Node* R) {
        if (trace_) {
            std::cout << "    заимствование у правого брата ";
            printNode(R);
            std::cout << ": " << P << " опускается, " << R->key1 << " поднимается\n";
        }
        E->key1 = P;
        E->keyCount = 1;        // E->left — его единственный сын, остаётся
        E->right = R->left;     // крайний левый сын брата -> к E направо

        P = R->key1;

        R->key1 = R->key2;      // R = [y], сыновья middle, right -> left, right
        R->keyCount = 1;
        R->left = R->middle;
        R->middle = nullptr;
    }

    /* Слияние с левым братом L = [x]:

             [ P ]
            /     \       ->     [x | P]
          [x]     [ ]

       E удаляется, его единственный сын становится правым сыном L. */
    void mergeIntoLeft(Node* L, const T& P, Node* E) {
        if (trace_) {
            std::cout << "    слияние с левым братом ";
            printNode(L);
            std::cout << ": " << P << " опускается к нему\n";
        }
        L->key2 = P;
        L->keyCount = 2;
        L->middle = L->right;
        L->right = E->left;
        delete E;
    }

    /* Слияние с правым братом R = [y]:

             [ P ]
            /     \       ->     [P | y]
          [ ]     [y]

       E удаляется, его единственный сын становится левым сыном R. */
    void mergeIntoRight(Node* E, const T& P, Node* R) {
        if (trace_) {
            std::cout << "    слияние с правым братом ";
            printNode(R);
            std::cout << ": " << P << " опускается к нему\n";
        }
        R->key2 = R->key1;
        R->key1 = P;
        R->keyCount = 2;
        R->middle = R->left;
        R->left = E->left;
        delete E;
    }

    // Сын child узла parent опустел. Сначала пробуем занять у брата
    // с двумя ключами, если не у кого — сливаем с братом.
    void fixEmpty(Node* parent, Node* child) {
        // ---------- Родитель — 2-узел [P]: сыновья left, right ----------
        if (parent->keyCount == 1) {
            if (child == parent->left) {
                Node* brother = parent->right;
                if (brother->keyCount == 2) {
                    borrowFromRight(child, parent->key1, brother);
                    return;
                }
                mergeIntoRight(child, parent->key1, brother);
                parent->left = brother;    // единственный сын родителя — в left
            } else {
                Node* brother = parent->left;
                if (brother->keyCount == 2) {
                    borrowFromLeft(brother, parent->key1, child);
                    return;
                }
                mergeIntoLeft(brother, parent->key1, child);
            }
            // Ключ родителя ушёл вниз — родитель опустел,
            // его починит уже его родитель
            parent->keyCount = 0;
            parent->right = nullptr;
            if (trace_) std::cout << "    родитель опустел -> чиним уровнем выше\n";
            return;
        }

        // ---------- Родитель — 3-узел [P1 | P2]: сыновья left, middle, right ----------
        // Тут родитель не опустеет: после слияния у него останется 1 ключ.
        if (child == parent->left) {
            Node* brother = parent->middle;
            if (brother->keyCount == 2) {
                borrowFromRight(child, parent->key1, brother);
                return;
            }
            mergeIntoRight(child, parent->key1, brother);
            // [P1 | P2] -> [P2], сыновья brother, right
            parent->key1 = parent->key2;
            parent->left = brother;
        } else if (child == parent->middle) {
            if (parent->left->keyCount == 2) {
                borrowFromLeft(parent->left, parent->key1, child);
                return;
            }
            if (parent->right->keyCount == 2) {
                borrowFromRight(child, parent->key2, parent->right);
                return;
            }
            mergeIntoLeft(parent->left, parent->key1, child);
            // [P1 | P2] -> [P2], сыновья left, right
            parent->key1 = parent->key2;
        } else {
            Node* brother = parent->middle;
            if (brother->keyCount == 2) {
                borrowFromLeft(brother, parent->key2, child);
                return;
            }
            mergeIntoLeft(brother, parent->key2, child);
            // [P1 | P2] -> [P1], сыновья left, brother
            parent->right = brother;
        }
        parent->keyCount = 1;
        parent->middle = nullptr;
    }

    // Самый маленький ключ поддерева: всё время влево до листа
    static T minKey(Node* node) {
        while (!node->isLeaf()) node = node->left;
        return node->key1;
    }

    void removeRec(Node* node, const T& value) {
        // ---------- ЛИСТ: просто убираем ключ ----------
        if (node->isLeaf()) {
            if (value == node->key1) node->key1 = node->key2;   // второй ключ сдвигается на место первого
            node->keyCount--;
            if (trace_) {
                std::cout << "    убрали " << value << " из листа -> ";
                printNode(node);
                std::cout << (node->keyCount == 0 ? " (лист опустел)\n" : "\n");
            }
            return;
        }

        // ---------- ВНУТРЕННИЙ УЗЕЛ ----------
        Node* child;
        if (value == node->key1) {
            // Преемник key1 — минимум сына сразу справа от key1
            child = (node->keyCount == 2) ? node->middle : node->right;
            T successor = minKey(child);
            if (trace_)
                std::cout << "    " << value << " во внутреннем узле -> заменяем преемником "
                          << successor << " и удаляем " << successor << " из листа\n";
            node->key1 = successor;
            removeRec(child, successor);
        } else if (node->keyCount == 2 && value == node->key2) {
            // Преемник key2 — минимум правого сына
            child = node->right;
            T successor = minKey(child);
            if (trace_)
                std::cout << "    " << value << " во внутреннем узле -> заменяем преемником "
                          << successor << " и удаляем " << successor << " из листа\n";
            node->key2 = successor;
            removeRec(child, successor);
        } else {
            child = childFor(node, value);
            removeRec(child, value);
        }

        if (child->keyCount == 0) fixEmpty(node, child);
    }

    // ---------------------------------------------------------------
    // ОБХОДЫ И ПРОВЕРКА
    // ---------------------------------------------------------------

    // Симметричный обход: left, key1, middle, key2, right
    void inOrderRec(Node* node, std::vector<T>& result) const {
        if (!node) return;
        inOrderRec(node->left, result);
        result.push_back(node->key1);
        if (node->keyCount == 2) {
            inOrderRec(node->middle, result);
            result.push_back(node->key2);
        }
        inOrderRec(node->right, result);
    }

    // Проверка правил. Возвращает глубину листьев поддерева
    // или -1, если что-то нарушено. low/high — границы ключей (как в BST).
    int checkRec(Node* node, const T* low, const T* high, size_t& count) const {
        if (node->keyCount < 1 || node->keyCount > 2) return -1;            // 1 или 2 ключа
        if (node->keyCount == 2 && !(node->key1 < node->key2)) return -1;
        const T& last = (node->keyCount == 2) ? node->key2 : node->key1;
        if (low && !(*low < node->key1)) return -1;                          // порядок BST
        if (high && !(last < *high)) return -1;
        count += node->keyCount;

        if (node->isLeaf()) return (node->middle || node->right) ? -1 : 1;

        int dl, dm, dr;
        if (node->keyCount == 1) {
            if (!node->right || node->middle) return -1;                     // у 2-узла 2 сына
            dl = checkRec(node->left, low, &node->key1, count);
            dr = checkRec(node->right, &node->key1, high, count);
            dm = dl;
        } else {
            if (!node->middle || !node->right) return -1;                    // у 3-узла 3 сына
            dl = checkRec(node->left, low, &node->key1, count);
            dm = checkRec(node->middle, &node->key1, &node->key2, count);
            dr = checkRec(node->right, &node->key2, high, count);
        }
        if (dl < 0 || dm != dl || dr != dl) return -1;                       // листья на одной глубине
        return dl + 1;
    }

public:
    // ---------------------------------------------------------------
    // КОНСТРУКТОРЫ
    // ---------------------------------------------------------------
    // TwoThreeTreeSimple<int> a;              — пустое дерево
    // TwoThreeTreeSimple<int> b{10, 20, 30};  — сразу с элементами
    TwoThreeTreeSimple() : root_(nullptr), size_(0), trace_(false) {}

    TwoThreeTreeSimple(std::initializer_list<T> values) : root_(nullptr), size_(0), trace_(false) {
        for (const T& v : values) insert(v);
    }

    ~TwoThreeTreeSimple() {
        clearRecursive(root_);
    }

    // Копирование запрещено: две копии указывали бы на одни и те же узлы
    TwoThreeTreeSimple(const TwoThreeTreeSimple&) = delete;
    TwoThreeTreeSimple& operator=(const TwoThreeTreeSimple&) = delete;

    size_t size() const { return size_; }
    bool empty() const { return size_ == 0; }

    // Высота = число уровней (все листья на одной глубине)
    int height() const {
        int h = 0;
        for (Node* cur = root_; cur; cur = cur->left) ++h;
        return h;
    }

    void setTrace(bool on) { trace_ = on; }

    bool contains(const T& value) const {
        return findNode(value) != nullptr;
    }

    // Вставка. false — такое число уже есть.
    bool insert(const T& value) {
        if (contains(value)) {
            if (trace_) std::cout << "  " << value << " уже есть в дереве\n";
            return false;
        }
        if (trace_) std::cout << "  вставка " << value << ":\n";

        if (!root_) {
            root_ = new Node(value);
            if (trace_) std::cout << "    дерево пустое -> корень [" << value << "]\n";
        } else {
            Split s = insertRec(root_, value);
            if (s.happened) {
                // Разделился корень: над ним новый корень, дерево выросло вверх
                Node* newRoot = new Node(s.up);
                newRoot->left = root_;
                newRoot->right = s.right;
                root_ = newRoot;
                if (trace_)
                    std::cout << "    корень разделился -> новый корень [" << s.up
                              << "], высота +1\n";
            }
        }
        ++size_;
        return true;
    }

    // Удаление. false — такого числа нет.
    bool remove(const T& value) {
        if (!contains(value)) {
            if (trace_) std::cout << "  " << value << " нет в дереве\n";
            return false;
        }
        if (trace_) std::cout << "  удаление " << value << ":\n";

        removeRec(root_, value);

        if (root_->keyCount == 0) {
            // Корень опустел: его единственный сын (в left) становится корнем.
            // Если корень был листом, left == nullptr — дерево пустое.
            Node* old = root_;
            root_ = old->left;
            delete old;
            if (trace_) {
                if (root_) {
                    std::cout << "    корень опустел -> новый корень ";
                    printNode(root_);
                    std::cout << ", высота -1\n";
                } else {
                    std::cout << "    дерево стало пустым\n";
                }
            }
        }
        --size_;
        return true;
    }

    // Узел числа и его сыновья:
    //   20 лежит в узле [20 | 40] (корень): дети [10], [30], [50 | 60]
    void printChildren(const T& value) const {
        Node* node = findNode(value);
        std::cout << "  " << value;
        if (!node) {
            std::cout << ": такого числа в дереве нет\n";
            return;
        }
        std::cout << " лежит в узле ";
        printNode(node);
        if (node == root_) std::cout << " (корень)";

        if (node->isLeaf()) {
            std::cout << ": это лист, детей нет\n";
            return;
        }
        std::cout << ": дети ";
        std::vector<Node*> kids = children(node);
        for (size_t i = 0; i < kids.size(); ++i) {
            if (i > 0) std::cout << ", ";
            printNode(kids[i]);
        }
        std::cout << "\n";
    }

    // Симметричный обход: значения по возрастанию
    std::vector<T> inOrder() const {
        std::vector<T> result;
        inOrderRec(root_, result);
        return result;
    }

    // true, если выполняются все правила 2-3 дерева и size_ верен
    bool isValid() const {
        if (!root_) return size_ == 0;
        size_t count = 0;
        return checkRec(root_, nullptr, nullptr, count) > 0 && count == size_;
    }

    // Печать по уровням
    void print() const {
        if (!root_) {
            std::cout << "    (дерево пустое)\n";
            return;
        }
        std::vector<Node*> level{root_};
        int depth = 1;
        while (!level.empty()) {
            std::cout << "    уровень " << depth << ":  ";
            std::vector<Node*> next;
            for (Node* node : level) {
                printNode(node);
                std::cout << "  ";
                for (Node* child : children(node)) next.push_back(child);
            }
            std::cout << "\n";
            level = next;
            ++depth;
        }
    }
};
