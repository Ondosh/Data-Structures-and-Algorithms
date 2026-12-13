#pragma once

#include <iostream>
#include <vector>
#include <initializer_list>

// =========================================================================
// 2-3 ДЕРЕВО
// =========================================================================
//
// Дерево поиска, в котором узел хранит 1 или 2 ключа:
//
//   2-узел: [a]      — 2 ребёнка:  < a  |  > a
//   3-узел: [a | b]  — 3 ребёнка:  < a  |  между a и b  |  > b
//
// Правила:
//   1) в узле 1 или 2 ключа, ключи в узле по возрастанию;
//   2) у листа детей нет, у внутреннего узла детей = ключей + 1;
//   3) ВСЕ ЛИСТЬЯ НА ОДНОЙ ГЛУБИНЕ — дерево идеально сбалансировано.
//
// Высота от log3(n + 1) до log2(n + 1), поиск, вставка и удаление — O(log n).
// Поворотов и цветов нет. Баланс держится на трёх операциях:
//
//   * РАЗДЕЛЕНИЕ (вставка). Ключ всегда кладём в лист. Если в узле стало
//     3 ключа [a | b | c], средний b поднимается к родителю, а узел
//     делится на [a] и [c]. Если разделился корень, над ним появляется
//     новый корень [b] — дерево растёт ВВЕРХ, высота +1.
//
//   * ЗАИМСТВОВАНИЕ (удаление). Узел опустел, а у соседнего брата 2 ключа:
//     ключ родителя опускается в пустой узел, ключ брата поднимается
//     на его место.
//
//   * СЛИЯНИЕ (удаление). Узел опустел, а у брата 1 ключ: брат и ключ
//     родителя склеиваются в один узел. У родителя ключей стало меньше —
//     он сам может опустеть, тогда чиним уровнем выше. Если опустел
//     корень, его место занимает единственный ребёнок — высота -1.
//
// Ключи и дети лежат в std::vector: так разделение и слияние — это
// обычные insert/erase, без ручного сдвига элементов.
//
// setTrace(true) печатает каждый шаг.

template <typename T>
class TwoThreeTree {
private:
    struct Node {
        std::vector<T> keys;          // 1 или 2 ключа (на время — 0 или 3)
        std::vector<Node*> children;  // 0 у листа, иначе keys.size() + 1

        bool isLeaf() const { return children.empty(); }
    };

    // Результат вставки в поддерево: разделился ли его корень.
    // Если да — левая половина осталась в старом узле, middle нужно
    // поднять к родителю, right — новый правый узел.
    struct SplitResult {
        bool happened;
        T middle;
        Node* right;
    };

    Node* root_;   // корень (nullptr, если дерево пустое)
    size_t size_;  // количество ключей
    bool trace_;   // печатать ли шаги

    // ---------------------------------------------------------------
    // ВСПОМОГАТЕЛЬНОЕ
    // ---------------------------------------------------------------

    // Узел в виде текста: [10 | 20]
    static void printNode(Node* node) {
        std::cout << "[";
        for (size_t i = 0; i < node->keys.size(); ++i) {
            if (i > 0) std::cout << " | ";
            std::cout << node->keys[i];
        }
        std::cout << "]";
    }

    // В какого ребёнка идти за value: 0 — левый, 1 — средний, 2 — правый.
    // Это номер первого ключа, который больше value.
    static size_t childIndex(Node* node, const T& value) {
        size_t i = 0;
        while (i < node->keys.size() && node->keys[i] < value) ++i;
        return i;
    }

    // Позиция value среди ключей узла или -1, если его там нет
    static int keyIndex(Node* node, const T& value) {
        for (size_t i = 0; i < node->keys.size(); ++i)
            if (!(node->keys[i] < value) && !(value < node->keys[i])) return static_cast<int>(i);
        return -1;
    }

    // Узел, в котором лежит value, или nullptr
    Node* findNode(const T& value) const {
        Node* cur = root_;
        while (cur) {
            if (keyIndex(cur, value) >= 0) return cur;
            if (cur->isLeaf()) return nullptr;
            cur = cur->children[childIndex(cur, value)];
        }
        return nullptr;
    }

    static void clearRecursive(Node* node) {
        if (!node) return;
        for (Node* child : node->children) clearRecursive(child);
        delete node;
    }

    // ---------------------------------------------------------------
    // ВСТАВКА
    // ---------------------------------------------------------------
    //
    // Спускаемся до листа и кладём ключ туда. На обратном пути
    // (после возврата из рекурсии) проверяем: если в узле 3 ключа —
    // делим его и отдаём средний ключ родителю.
    //
    //   [10 | 20 | 30]   ->   20 уходит вверх,   [10]   [30]
    //
    // У внутреннего узла с 3 ключами 4 ребёнка: первые два достаются
    // левой половине, последние два — правой.

    SplitResult insertRec(Node* node, const T& value) {
        if (node->isLeaf()) {
            // Лист: вставляем ключ на своё место по возрастанию
            size_t pos = childIndex(node, value);
            node->keys.insert(node->keys.begin() + pos, value);
            if (trace_) {
                std::cout << "    кладём " << value << " в лист -> ";
                printNode(node);
                std::cout << "\n";
            }
        } else {
            // Внутренний узел: спускаемся в нужного ребёнка
            size_t i = childIndex(node, value);
            SplitResult s = insertRec(node->children[i], value);

            // Ребёнок разделился: забираем его средний ключ к себе,
            // а новый правый узел ставим сразу после ребёнка
            if (s.happened) {
                node->keys.insert(node->keys.begin() + i, s.middle);
                node->children.insert(node->children.begin() + i + 1, s.right);
                if (trace_) {
                    std::cout << "    " << s.middle << " поднялся в родителя -> ";
                    printNode(node);
                    std::cout << "\n";
                }
            }
        }

        // 1 или 2 ключа — всё в порядке
        if (node->keys.size() < 3) return {false, T(), nullptr};

        // 3 ключа — переполнение, делим узел
        if (trace_) {
            std::cout << "    ";
            printNode(node);
            std::cout << " переполнен: " << node->keys[1] << " идёт вверх, узел делится на ["
                      << node->keys[0] << "] и [" << node->keys[2] << "]\n";
        }

        Node* right = new Node();
        right->keys.push_back(node->keys[2]);
        if (!node->isLeaf()) {
            right->children.push_back(node->children[2]);
            right->children.push_back(node->children[3]);
            node->children.resize(2);
        }

        T middle = node->keys[1];
        node->keys.resize(1);   // в старом узле остаётся только левый ключ
        return {true, middle, right};
    }

    // ---------------------------------------------------------------
    // УДАЛЕНИЕ
    // ---------------------------------------------------------------
    //
    // Удаляем всегда из листа. Если ключ во внутреннем узле — заменяем его
    // преемником (самым маленьким ключом справа от него, он всегда в листе)
    // и удаляем преемника из листа. Как в BST.
    //
    // Если после удаления ребёнок опустел (0 ключей), родитель чинит его
    // через fixEmptyChild. Родитель сам может опустеть после слияния —
    // тогда его починит уже его родитель на обратном пути рекурсии.

    // Самый маленький ключ поддерева: всё время влево до листа
    static const T& minKey(Node* node) {
        while (!node->isLeaf()) node = node->children[0];
        return node->keys[0];
    }

    void removeRec(Node* node, const T& value) {
        int k = keyIndex(node, value);

        if (node->isLeaf()) {
            // Лист: просто убираем ключ. Если это был 2-узел, лист опустеет,
            // и его починит родитель.
            node->keys.erase(node->keys.begin() + k);
            if (trace_) {
                std::cout << "    убрали " << value << " из листа -> ";
                printNode(node);
                std::cout << (node->keys.empty() ? " (лист опустел)\n" : "\n");
            }
            return;
        }

        size_t i;
        if (k >= 0) {
            // Ключ во внутреннем узле: меняем его на преемника
            // и удаляем преемника из правого от ключа поддерева
            T successor = minKey(node->children[k + 1]);
            if (trace_)
                std::cout << "    " << value << " во внутреннем узле -> заменяем преемником "
                          << successor << " и удаляем " << successor << " из листа\n";
            node->keys[k] = successor;
            i = k + 1;
            removeRec(node->children[i], successor);
        } else {
            i = childIndex(node, value);
            removeRec(node->children[i], value);
        }

        if (node->children[i]->keys.empty()) fixEmptyChild(node, i);
    }

    // Ребёнок parent->children[i] опустел: у него 0 ключей
    // и 0 детей (лист) или 1 ребёнок (внутренний узел после слияния).
    void fixEmptyChild(Node* parent, size_t i) {
        Node* child = parent->children[i];
        Node* leftBrother = (i > 0) ? parent->children[i - 1] : nullptr;
        Node* rightBrother = (i + 1 < parent->children.size()) ? parent->children[i + 1] : nullptr;

        /* ---- 1. ЗАИМСТВОВАНИЕ У ЛЕВОГО БРАТА (у него 2 ключа) ----

                  [ P ]                [ b ]
                 /     \      ->      /     \
             [a | b]   [ ]          [a]     [P]

           Ключ родителя P опускается в пустой узел, правый ключ брата b
           поднимается на место P. Порядок сохраняется: a < b < P.
           Последний ребёнок брата переходит к пустому узлу первым ребёнком. */
        if (leftBrother && leftBrother->keys.size() == 2) {
            if (trace_) {
                std::cout << "    заимствование у левого брата ";
                printNode(leftBrother);
                std::cout << ": " << parent->keys[i - 1] << " опускается, "
                          << leftBrother->keys[1] << " поднимается\n";
            }
            child->keys.insert(child->keys.begin(), parent->keys[i - 1]);
            parent->keys[i - 1] = leftBrother->keys.back();
            leftBrother->keys.pop_back();
            if (!leftBrother->isLeaf()) {
                child->children.insert(child->children.begin(), leftBrother->children.back());
                leftBrother->children.pop_back();
            }
            return;
        }

        /* ---- 2. ЗАИМСТВОВАНИЕ У ПРАВОГО БРАТА (у него 2 ключа) ----

                [ P ]                  [ a ]
               /     \       ->       /     \
             [ ]   [a | b]          [P]     [b]

           Зеркально: P опускается, левый ключ брата a поднимается. */
        if (rightBrother && rightBrother->keys.size() == 2) {
            if (trace_) {
                std::cout << "    заимствование у правого брата ";
                printNode(rightBrother);
                std::cout << ": " << parent->keys[i] << " опускается, "
                          << rightBrother->keys[0] << " поднимается\n";
            }
            child->keys.push_back(parent->keys[i]);
            parent->keys[i] = rightBrother->keys.front();
            rightBrother->keys.erase(rightBrother->keys.begin());
            if (!rightBrother->isLeaf()) {
                child->children.push_back(rightBrother->children.front());
                rightBrother->children.erase(rightBrother->children.begin());
            }
            return;
        }

        /* ---- 3. СЛИЯНИЕ (у брата только 1 ключ, занять нечего) ----

                 [ P ]
                /     \       ->     [a | P]
              [a]     [ ]

           Брат и ключ родителя склеиваются в один 3-узел, пустой узел
           удаляется. У родителя становится на 1 ключ и 1 ребёнка меньше. */
        if (leftBrother) {
            if (trace_) {
                std::cout << "    слияние с левым братом ";
                printNode(leftBrother);
                std::cout << ": " << parent->keys[i - 1] << " опускается к нему\n";
            }
            leftBrother->keys.push_back(parent->keys[i - 1]);
            if (!child->isLeaf()) leftBrother->children.push_back(child->children[0]);
            parent->keys.erase(parent->keys.begin() + (i - 1));
            parent->children.erase(parent->children.begin() + i);
        } else {
            if (trace_) {
                std::cout << "    слияние с правым братом ";
                printNode(rightBrother);
                std::cout << ": " << parent->keys[i] << " опускается к нему\n";
            }
            rightBrother->keys.insert(rightBrother->keys.begin(), parent->keys[i]);
            if (!child->isLeaf())
                rightBrother->children.insert(rightBrother->children.begin(), child->children[0]);
            parent->keys.erase(parent->keys.begin() + i);
            parent->children.erase(parent->children.begin() + i);
        }
        delete child;

        if (trace_ && parent->keys.empty())
            std::cout << "    родитель опустел -> чиним уровнем выше\n";
    }

    // ---------------------------------------------------------------
    // ОБХОДЫ И ПРОВЕРКА
    // ---------------------------------------------------------------

    // Симметричный обход: ребёнок 0, ключ 0, ребёнок 1, ключ 1, ребёнок 2
    void inOrderRec(Node* node, std::vector<T>& result) const {
        if (!node) return;
        for (size_t i = 0; i < node->keys.size(); ++i) {
            if (!node->isLeaf()) inOrderRec(node->children[i], result);
            result.push_back(node->keys[i]);
        }
        if (!node->isLeaf()) inOrderRec(node->children.back(), result);
    }

    // Проверка правил. Возвращает глубину листьев поддерева
    // или -1, если что-то нарушено. low/high — границы ключей (как в BST).
    int checkRec(Node* node, const T* low, const T* high, size_t& count) const {
        size_t n = node->keys.size();
        if (n < 1 || n > 2) return -1;                                      // правило 1
        if (n == 2 && !(node->keys[0] < node->keys[1])) return -1;
        if (low && !(*low < node->keys[0])) return -1;                     // порядок BST
        if (high && !(node->keys[n - 1] < *high)) return -1;
        count += n;

        if (node->isLeaf()) return 1;
        if (node->children.size() != n + 1) return -1;                     // правило 2

        int depth = -1;
        for (size_t i = 0; i <= n; ++i) {
            const T* lo = (i == 0) ? low : &node->keys[i - 1];
            const T* hi = (i == n) ? high : &node->keys[i];
            int d = checkRec(node->children[i], lo, hi, count);
            if (d < 0) return -1;
            if (depth < 0) depth = d;
            else if (d != depth) return -1;                                 // правило 3
        }
        return depth + 1;
    }

public:
    // ---------------------------------------------------------------
    // КОНСТРУКТОРЫ
    // ---------------------------------------------------------------
    // TwoThreeTree<int> a;              — пустое дерево
    // TwoThreeTree<int> b{10, 20, 30};  — сразу с элементами (каждый через insert)
    TwoThreeTree() : root_(nullptr), size_(0), trace_(false) {}

    TwoThreeTree(std::initializer_list<T> values) : root_(nullptr), size_(0), trace_(false) {
        for (const T& v : values) insert(v);
    }

    ~TwoThreeTree() {
        clearRecursive(root_);
    }

    // Копирование запрещено: две копии указывали бы на одни и те же узлы
    TwoThreeTree(const TwoThreeTree&) = delete;
    TwoThreeTree& operator=(const TwoThreeTree&) = delete;

    size_t size() const { return size_; }
    bool empty() const { return size_ == 0; }

    // Высота = число уровней (все листья на одной глубине,
    // поэтому достаточно идти всё время влево)
    int height() const {
        int h = 0;
        for (Node* cur = root_; cur; cur = cur->isLeaf() ? nullptr : cur->children[0]) ++h;
        return h;
    }

    void setTrace(bool on) { trace_ = on; }

    // ---------------------------------------------------------------
    // ПОИСК: в узле сравниваем с 1–2 ключами и идём в одну из 2–3 веток
    // ---------------------------------------------------------------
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
            root_ = new Node();
            root_->keys.push_back(value);
            if (trace_) std::cout << "    дерево пустое -> корень [" << value << "]\n";
        } else {
            SplitResult s = insertRec(root_, value);
            if (s.happened) {
                // Разделился корень: над ним новый корень, дерево выросло вверх
                Node* newRoot = new Node();
                newRoot->keys.push_back(s.middle);
                newRoot->children.push_back(root_);
                newRoot->children.push_back(s.right);
                root_ = newRoot;
                if (trace_)
                    std::cout << "    корень разделился -> новый корень [" << s.middle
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

        if (root_->keys.empty()) {
            // Корень опустел: либо дерево стало пустым (корень был листом),
            // либо после слияния у него остался один ребёнок — он и станет
            // корнем. Высота -1.
            Node* old = root_;
            root_ = old->isLeaf() ? nullptr : old->children[0];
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

    // ---------------------------------------------------------------
    // ДЕТИ УЗЛА — чтобы после вставки/удаления видеть, как устроен узел:
    //   20 лежит в узле [20 | 40] (корень): дети [10], [30], [50 | 60]
    // ---------------------------------------------------------------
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
        inOrderRec(root_, result);
        return result;
    }

    // true, если выполняются все 3 правила, порядок поиска и size_ верен
    bool isValid() const {
        if (!root_) return size_ == 0;
        size_t count = 0;
        return checkRec(root_, nullptr, nullptr, count) > 0 && count == size_;
    }

    // Печать по уровням — сразу видно, что листья на одной глубине:
    //   уровень 1:  [40]
    //   уровень 2:  [20]  [60]
    //   уровень 3:  [5 | 10]  [30]  [50]  [70]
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
