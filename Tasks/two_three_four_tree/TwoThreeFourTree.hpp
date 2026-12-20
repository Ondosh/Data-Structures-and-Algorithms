#pragma once

#include <iostream>
#include <vector>
#include <initializer_list>

// =========================================================================
// 2-3-4 ДЕРЕВО
// =========================================================================
//
// Как 2-3 дерево, но в узле может быть до 3 ключей:
//
//   2-узел: [a]          — 2 сына
//   3-узел: [a | b]      — 3 сына
//   4-узел: [a | b | c]  — 4 сына
//
// Правила:
//   1) в узле от 1 до 3 ключей, ключи по возрастанию;
//   2) у листа сыновей нет, у внутреннего узла сыновей = ключей + 1;
//   3) все листья на одной глубине.
//
// ГЛАВНОЕ ОТЛИЧИЕ ОТ 2-3 ДЕРЕВА — когда чиним дерево.
//
//   2-3:    спускаемся до листа, меняем его, а потом чиним узлы
//           на обратном пути вверх (поэтому там рекурсия).
//   2-3-4:  чиним ЗАРАНЕЕ, по дороге вниз. Дошли до листа — просто
//           вставили или удалили ключ, возвращаться наверх не нужно.
//           Поэтому здесь обычный цикл while, без рекурсии.
//
//   * ВСТАВКА: перед входом в сына с 3 ключами делим его. Тогда в узле,
//     где мы стоим, всегда есть место для ключа, поднявшегося снизу.
//
//   * УДАЛЕНИЕ: перед входом в сына с 1 ключом добавляем ему второй
//     (занимаем у брата или сливаем с братом). Тогда узел, из которого
//     забирают ключ, никогда не пустеет.
//
// setTrace(true) печатает каждый шаг.

template <typename T>
class TwoThreeFourTree {
private:
    struct Node {
        std::vector<T> keys;          // от 1 до 3 ключей
        std::vector<Node*> children;  // 0 у листа, иначе keys.size() + 1

        bool isLeaf() const { return children.empty(); }
        bool isFull() const { return keys.size() == 3; }
    };

    Node* root_;   // корень (nullptr, если дерево пустое)
    size_t size_;  // количество ключей
    bool trace_;   // печатать ли шаги

    // ---------------------------------------------------------------
    // ВСПОМОГАТЕЛЬНОЕ
    // ---------------------------------------------------------------

    // Узел в виде текста: [10 | 20 | 30]
    static void printNode(Node* node) {
        std::cout << "[";
        for (size_t i = 0; i < node->keys.size(); ++i) {
            if (i > 0) std::cout << " | ";
            std::cout << node->keys[i];
        }
        std::cout << "]";
    }

    // Сколько ключей узла меньше value. Это и номер сына, в которого
    // идти за value, и место value среди ключей.
    static size_t childIndex(Node* node, const T& value) {
        size_t i = 0;
        while (i < node->keys.size() && node->keys[i] < value) ++i;
        return i;
    }

    // Лежит ли value в самом узле на месте i = childIndex(node, value)
    static bool hasKeyAt(Node* node, size_t i, const T& value) {
        return i < node->keys.size() && !(value < node->keys[i]);
    }

    // Узел, в котором лежит value, или nullptr
    Node* findNode(const T& value) const {
        Node* cur = root_;
        while (cur) {
            size_t i = childIndex(cur, value);
            if (hasKeyAt(cur, i, value)) return cur;
            if (cur->isLeaf()) return nullptr;
            cur = cur->children[i];
        }
        return nullptr;
    }

    // Самый маленький ключ поддерева: всё время влево до листа
    static T minKey(Node* node) {
        while (!node->isLeaf()) node = node->children[0];
        return node->keys[0];
    }

    static void clearRecursive(Node* node) {
        if (!node) return;
        for (Node* child : node->children) clearRecursive(child);
        delete node;
    }

    // ---------------------------------------------------------------
    // ДЕЛЕНИЕ (для вставки)
    // ---------------------------------------------------------------

    /* Делит полного сына parent->children[i]. В parent точно есть место.

             [ P ]                    [ P | b ]
                  \          ->       /   |    \
               [a | b | c]          ...  [a]   [c]

       b поднимается к родителю, 4 внука делятся поровну:
       первые два остаются у [a], последние два уходят к [c]. */
    void splitChild(Node* parent, size_t i) {
        Node* left = parent->children[i];
        if (trace_) {
            std::cout << "    ";
            printNode(left);
            std::cout << " полный -> делим заранее: " << left->keys[1] << " идёт вверх\n";
        }

        Node* right = new Node();
        right->keys.push_back(left->keys[2]);
        if (!left->isLeaf()) {
            right->children.push_back(left->children[2]);
            right->children.push_back(left->children[3]);
            left->children.resize(2);
        }

        parent->keys.insert(parent->keys.begin() + i, left->keys[1]);
        parent->children.insert(parent->children.begin() + i + 1, right);

        left->keys.resize(1);   // в старом узле остаётся только a
    }

    // ---------------------------------------------------------------
    // ПОПОЛНЕНИЕ (для удаления)
    // ---------------------------------------------------------------

    // У сына parent->children[i] 1 ключ — добавляем ему ещё.
    // Сначала пробуем занять у брата, если не у кого — сливаем с братом.
    void fillChild(Node* parent, size_t i) {
        bool leftIsRich = i > 0 && parent->children[i - 1]->keys.size() >= 2;
        bool rightIsRich = i + 1 < parent->children.size() &&
                           parent->children[i + 1]->keys.size() >= 2;

        if (leftIsRich) borrowFromLeft(parent, i);
        else if (rightIsRich) borrowFromRight(parent, i);
        else if (i > 0) mergeChildren(parent, i - 1);   // с левым братом
        else mergeChildren(parent, i);                  // с правым братом
    }

    /* Заимствование у левого брата:

              [ P ]                 [ b ]
             /     \      ->       /     \
         [a | b]   [x]           [a]   [P | x]          */
    void borrowFromLeft(Node* parent, size_t i) {
        Node* child = parent->children[i];
        Node* brother = parent->children[i - 1];
        T& parentKey = parent->keys[i - 1];   // ключ между братом и сыном
        if (trace_) {
            std::cout << "    в ";
            printNode(child);
            std::cout << " 1 ключ -> занимаем у левого брата ";
            printNode(brother);
            std::cout << ": " << parentKey << " опускается, " << brother->keys.back()
                      << " поднимается\n";
        }

        child->keys.insert(child->keys.begin(), parentKey);
        parentKey = brother->keys.back();
        brother->keys.pop_back();

        if (!child->isLeaf()) {   // крайний правый сын брата переходит к child
            child->children.insert(child->children.begin(), brother->children.back());
            brother->children.pop_back();
        }
    }

    /* Заимствование у правого брата:

            [ P ]                   [ a ]
           /     \        ->       /     \
         [x]   [a | b]         [x | P]   [b]            */
    void borrowFromRight(Node* parent, size_t i) {
        Node* child = parent->children[i];
        Node* brother = parent->children[i + 1];
        T& parentKey = parent->keys[i];       // ключ между сыном и братом
        if (trace_) {
            std::cout << "    в ";
            printNode(child);
            std::cout << " 1 ключ -> занимаем у правого брата ";
            printNode(brother);
            std::cout << ": " << parentKey << " опускается, " << brother->keys.front()
                      << " поднимается\n";
        }

        child->keys.push_back(parentKey);
        parentKey = brother->keys.front();
        brother->keys.erase(brother->keys.begin());

        if (!child->isLeaf()) {   // крайний левый сын брата переходит к child
            child->children.push_back(brother->children.front());
            brother->children.erase(brother->children.begin());
        }
    }

    /* Слияние сыновей i и i + 1 вместе с ключом родителя между ними.
       У обоих по 1 ключу, поэтому получается ровно 4-узел:

            [ P ]
           /     \        ->     [a | P | b]
         [a]     [b]

       Это деление (splitChild) наоборот. */
    void mergeChildren(Node* parent, size_t i) {
        Node* left = parent->children[i];
        Node* right = parent->children[i + 1];
        if (trace_) {
            std::cout << "    сливаем ";
            printNode(left);
            std::cout << " и ";
            printNode(right);
            std::cout << ", " << parent->keys[i] << " опускается к ним";
        }

        left->keys.push_back(parent->keys[i]);
        left->keys.push_back(right->keys[0]);
        for (Node* child : right->children) left->children.push_back(child);

        parent->keys.erase(parent->keys.begin() + i);
        parent->children.erase(parent->children.begin() + i + 1);
        delete right;

        if (trace_) {
            std::cout << " -> ";
            printNode(left);
            std::cout << "\n";
        }
    }

    // ---------------------------------------------------------------
    // ОБХОД И ПРОВЕРКА
    // ---------------------------------------------------------------

    // Симметричный обход: сын 0, ключ 0, сын 1, ключ 1, ...
    void inOrderRec(Node* node, std::vector<T>& result) const {
        for (size_t i = 0; i < node->keys.size(); ++i) {
            if (!node->isLeaf()) inOrderRec(node->children[i], result);
            result.push_back(node->keys[i]);
        }
        if (!node->isLeaf()) inOrderRec(node->children.back(), result);
    }

    // Проверка правил. Возвращает высоту поддерева или -1, если что-то
    // нарушено. low/high — границы ключей (как в BST).
    int checkRec(Node* node, const T* low, const T* high, size_t& count) const {
        size_t n = node->keys.size();
        if (n < 1 || n > 3) return -1;                             // правило 1
        for (size_t i = 1; i < n; ++i)
            if (!(node->keys[i - 1] < node->keys[i])) return -1;
        if (low && !(*low < node->keys.front())) return -1;        // порядок поиска
        if (high && !(node->keys.back() < *high)) return -1;
        count += n;

        if (node->isLeaf()) return 1;
        if (node->children.size() != n + 1) return -1;             // правило 2

        int height = 0;
        for (size_t i = 0; i <= n; ++i) {
            const T* lo = (i == 0) ? low : &node->keys[i - 1];
            const T* hi = (i == n) ? high : &node->keys[i];
            int h = checkRec(node->children[i], lo, hi, count);
            if (h < 0) return -1;
            if (i == 0) height = h;
            else if (h != height) return -1;                       // правило 3
        }
        return height + 1;
    }

public:
    // ---------------------------------------------------------------
    // КОНСТРУКТОРЫ
    // ---------------------------------------------------------------
    // TwoThreeFourTree<int> a;              — пустое дерево
    // TwoThreeFourTree<int> b{10, 20, 30};  — сразу с элементами
    TwoThreeFourTree() : root_(nullptr), size_(0), trace_(false) {}

    TwoThreeFourTree(std::initializer_list<T> values) : root_(nullptr), size_(0), trace_(false) {
        for (const T& v : values) insert(v);
    }

    ~TwoThreeFourTree() {
        clearRecursive(root_);
    }

    // Копирование запрещено: две копии указывали бы на одни и те же узлы
    TwoThreeFourTree(const TwoThreeFourTree&) = delete;
    TwoThreeFourTree& operator=(const TwoThreeFourTree&) = delete;

    size_t size() const { return size_; }
    bool empty() const { return size_ == 0; }

    // Высота = число уровней. Все листья на одной глубине,
    // поэтому достаточно идти всё время влево.
    int height() const {
        int h = 0;
        for (Node* cur = root_; cur; cur = cur->isLeaf() ? nullptr : cur->children[0]) ++h;
        return h;
    }

    void setTrace(bool on) { trace_ = on; }

    // ---------------------------------------------------------------
    // ПОИСК — как в 2-3 дереве, только веток до 4
    // ---------------------------------------------------------------
    bool contains(const T& value) const {
        return findNode(value) != nullptr;
    }

    // ---------------------------------------------------------------
    // ВСТАВКА. false — такое число уже есть.
    // ---------------------------------------------------------------
    // Идём вниз и делим каждый полный узел, в который собираемся войти.
    // Лист, до которого дошли, точно не полный — просто кладём ключ.
    bool insert(const T& value) {
        if (contains(value)) {
            if (trace_) std::cout << "  " << value << " уже есть в дереве\n";
            return false;
        }
        if (trace_) std::cout << "  вставка " << value << ":\n";
        ++size_;

        if (!root_) {
            root_ = new Node();
            root_->keys.push_back(value);
            if (trace_) std::cout << "    дерево пустое -> корень [" << value << "]\n";
            return true;
        }

        // Полный корень: ставим над ним новый пустой корень и делим старый
        // как обычного сына. Только здесь растёт высота.
        if (root_->isFull()) {
            Node* newRoot = new Node();
            newRoot->children.push_back(root_);
            splitChild(newRoot, 0);
            root_ = newRoot;
            if (trace_) {
                std::cout << "    новый корень ";
                printNode(root_);
                std::cout << ", высота +1\n";
            }
        }

        Node* cur = root_;
        while (!cur->isLeaf()) {
            size_t i = childIndex(cur, value);
            if (cur->children[i]->isFull()) {
                splitChild(cur, i);
                i = childIndex(cur, value);   // в cur новый ключ — выбираем половину заново
            }
            cur = cur->children[i];
        }

        cur->keys.insert(cur->keys.begin() + childIndex(cur, value), value);
        if (trace_) {
            std::cout << "    кладём " << value << " в лист -> ";
            printNode(cur);
            std::cout << "\n";
        }
        return true;
    }

    // ---------------------------------------------------------------
    // УДАЛЕНИЕ. false — такого числа нет.
    // ---------------------------------------------------------------
    // Идём вниз и следим, чтобы в каждом узле, куда входим, было хотя бы
    // 2 ключа. Тогда из листа ключ можно просто убрать.
    bool remove(const T& value) {
        if (!contains(value)) {
            if (trace_) std::cout << "  " << value << " нет в дереве\n";
            return false;
        }
        if (trace_) std::cout << "  удаление " << value << ":\n";
        --size_;

        T target = value;   // что удаляем (может смениться на преемника)
        Node* cur = root_;

        while (!cur->isLeaf()) {
            size_t i = childIndex(cur, target);
            bool found = hasKeyAt(cur, i, target);

            // Куда идти дальше: если ключ здесь — в сына справа от него
            // (там преемник), иначе — в обычного сына
            size_t next = found ? i + 1 : i;

            // В сыне 1 ключ — сначала пополняем его
            if (cur->children[next]->keys.size() == 1) {
                fillChild(cur, next);

                // Слияние могло забрать у корня последний ключ:
                // корнем становится его единственный сын
                if (cur->keys.empty()) {
                    root_ = cur->children[0];
                    delete cur;
                    cur = root_;
                    if (trace_) {
                        std::cout << "    корень опустел -> новый корень ";
                        printNode(root_);
                        std::cout << ", высота -1\n";
                    }
                }
                continue;   // ключи сдвинулись — смотрим на узел заново
            }

            // Ключ во внутреннем узле: ставим на его место преемника
            // и дальше удаляем уже преемника
            if (found) {
                T successor = minKey(cur->children[next]);
                if (trace_)
                    std::cout << "    " << target << " во внутреннем узле -> заменяем преемником "
                              << successor << "\n";
                cur->keys[i] = successor;
                target = successor;
            }
            cur = cur->children[next];
        }

        cur->keys.erase(cur->keys.begin() + childIndex(cur, target));
        if (trace_) {
            std::cout << "    убрали " << target << " из листа -> ";
            printNode(cur);
            std::cout << "\n";
        }

        // Лист может опустеть, только если он же и корень
        if (cur->keys.empty()) {
            delete cur;
            root_ = nullptr;
            if (trace_) std::cout << "    дерево стало пустым\n";
        }
        return true;
    }

    // Узел числа и его сыновья:
    //   40 лежит в узле [20 | 40] (корень): дети [10], [30], [50 | 60 | 70]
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
        for (size_t i = 0; i < node->children.size(); ++i) {
            if (i > 0) std::cout << ", ";
            printNode(node->children[i]);
        }
        std::cout << "\n";
    }

    // Симметричный обход: значения по возрастанию
    std::vector<T> inOrder() const {
        std::vector<T> result;
        if (root_) inOrderRec(root_, result);
        return result;
    }

    // true, если выполняются все 3 правила, порядок поиска и size_ верен
    bool isValid() const {
        if (!root_) return size_ == 0;
        size_t count = 0;
        return checkRec(root_, nullptr, nullptr, count) > 0 && count == size_;
    }

    // Печать по уровням — видно, что листья на одной глубине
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
                for (Node* child : node->children) next.push_back(child);
            }
            std::cout << "\n";
            level = next;
            ++depth;
        }
    }
};
