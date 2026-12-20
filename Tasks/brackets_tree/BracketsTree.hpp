#pragma once

#include <algorithm>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

// =========================================================================
// ВОССТАНОВЛЕНИЕ ДЕРЕВА ПО СКОБКАМ
// =========================================================================
//
// Дерево обошли в глубину и записали две строки:
//
//   скобки: "(" при входе в узел, ")" при возврате из него;
//   числа:  значения узлов в порядке ВХОДА в них.
//
//   (()())  и  3,4,2   ->   3
//                           ├── 4
//                           └── 2
//
// Как восстановить. Помним узел, в котором сейчас стоим (cur), и читаем
// скобки слева направо:
//
//   "("  создаём сына у cur, берём для него следующее число, встаём в него;
//   ")"  встаём в отца.
//
// Самая первая "(" создаёт корень: в этот момент мы ещё нигде не стоим.
//
// Дерево не бинарное: сыновей у узла может быть сколько угодно.
//
// Обход могли начать с любого узла, и он становится корнем. Поэтому одно
// и то же дерево можно записать по-разному: (()()) 3,4,2 и ((())) 4,3,2.
// Связи между узлами при этом одинаковые (3-4 и 3-2), см. edges().
//
// Каждый символ читаем один раз — O(n).

class BracketsTree {
public:
    // Запись обхода: две строки из условия задачи
    struct Record {
        std::string brackets;
        std::string numbers;
    };

private:
    struct Node {
        int value;
        Node* parent;                  // отец: сюда возвращаемся по ")"
        std::vector<Node*> children;   // сыновья слева направо

        Node(int v, Node* p) : value(v), parent(p) {}
    };

    Node* root_;                 // узел, с которого начали обход
    std::vector<Node*> nodes_;   // все узлы в порядке создания

    // ---------------------------------------------------------------
    // ЧТЕНИЕ И ПРОВЕРКА ВХОДНЫХ СТРОК
    // ---------------------------------------------------------------

    // "3,4,2" -> {3, 4, 2}
    static std::vector<int> parseNumbers(const std::string& text) {
        std::vector<int> result;
        std::stringstream stream(text);
        std::string part;
        while (std::getline(stream, part, ',')) {   // кусок до следующей запятой
            std::stringstream one(part);
            int number;
            std::string extra;
            if (!(one >> number) || (one >> extra))
                throw std::invalid_argument("не число: \"" + part + "\"");
            result.push_back(number);
        }
        return result;
    }

    // Проверяет, что скобки задают ровно одно дерево.
    // open — сколько узлов сейчас открыто (на какой мы глубине).
    static void checkBrackets(const std::string& brackets, size_t numberCount) {
        size_t open = 0, nodes = 0;
        for (size_t i = 0; i < brackets.size(); ++i) {
            if (brackets[i] == '(') {
                // Корень уже закрыт, а начинается новый узел: "()()"
                if (open == 0 && nodes > 0)
                    throw std::invalid_argument("в строке больше одного дерева");
                ++open;
                ++nodes;
            } else if (brackets[i] == ')') {
                if (open == 0) throw std::invalid_argument("лишняя скобка )");
                --open;
            } else {
                throw std::invalid_argument("в строке скобок посторонний символ");
            }
        }
        if (nodes == 0) throw std::invalid_argument("строка скобок пустая");
        if (open != 0) throw std::invalid_argument("не хватает скобки )");
        if (nodes != numberCount)
            throw std::invalid_argument("чисел должно быть столько же, сколько скобок (");
    }

    // ---------------------------------------------------------------
    // ВОССТАНОВЛЕНИЕ — сама задача
    // ---------------------------------------------------------------
    void build(const std::string& brackets, const std::vector<int>& numbers, bool trace) {
        Node* cur = nullptr;   // где стоим; nullptr — ещё не вошли в дерево
        size_t next = 0;       // номер следующего числа

        for (char c : brackets) {
            if (c == '(') {
                Node* node = new Node(numbers[next++], cur);
                nodes_.push_back(node);

                if (cur) cur->children.push_back(node);
                else root_ = node;

                if (trace) {
                    std::cout << "  (  создаём " << node->value;
                    if (cur) std::cout << ", это сын " << cur->value << "\n";
                    else std::cout << ", это корень\n";
                }
                cur = node;
            } else {
                if (trace) {
                    std::cout << "  )  выходим из " << cur->value;
                    if (cur->parent) std::cout << ", возвращаемся в " << cur->parent->value << "\n";
                    else std::cout << ", это корень — дерево готово\n";
                }
                cur = cur->parent;
            }
        }
    }

    // ---------------------------------------------------------------
    // ОБХОД В ГЛУБИНУ ИЗ ЛЮБОГО УЗЛА
    // ---------------------------------------------------------------
    // Соседи узла — его сыновья и отец. Идём ко всем соседям, кроме того,
    // из которого пришли (from), иначе ходили бы туда-обратно бесконечно.
    static void walk(Node* node, Node* from, Record& record) {
        record.brackets += '(';
        if (!record.numbers.empty()) record.numbers += ',';
        record.numbers += std::to_string(node->value);

        for (Node* child : node->children)
            if (child != from) walk(child, node, record);
        if (node->parent && node->parent != from) walk(node->parent, node, record);

        record.brackets += ')';
    }

    // Печать с отступами: prefix — что стоит слева от узла
    static void printRec(Node* node, const std::string& prefix) {
        for (size_t i = 0; i < node->children.size(); ++i) {
            bool last = (i + 1 == node->children.size());
            std::cout << prefix << (last ? "└── " : "├── ") << node->children[i]->value << "\n";
            printRec(node->children[i], prefix + (last ? "    " : "│   "));
        }
    }

public:
    // BracketsTree a("(()())", "3,4,2");
    // Если строки неправильные — исключение std::invalid_argument.
    // Сначала проверяем строки и только потом создаём узлы: если бросить
    // исключение посреди построения, созданные узлы некому было бы удалить.
    BracketsTree(const std::string& brackets, const std::string& numbers, bool trace = false)
        : root_(nullptr) {
        std::vector<int> values = parseNumbers(numbers);
        checkBrackets(brackets, values.size());
        build(brackets, values, trace);
    }

    ~BracketsTree() {
        for (Node* node : nodes_) delete node;
    }

    // Копирование запрещено: две копии указывали бы на одни и те же узлы
    BracketsTree(const BracketsTree&) = delete;
    BracketsTree& operator=(const BracketsTree&) = delete;

    size_t size() const { return nodes_.size(); }

    // Обход из узла с номером index (0 — корень, дальше в порядке чисел
    // входной строки). Возвращает такие же две строки, как в условии.
    Record traverseFrom(size_t index) const {
        Record record;
        walk(nodes_.at(index), nullptr, record);
        return record;
    }

    // Все связи дерева парами {меньшее, большее} по возрастанию.
    // Не зависят от того, какой узел выбрали корнем.
    std::vector<std::pair<int, int>> edges() const {
        std::vector<std::pair<int, int>> result;
        for (Node* node : nodes_)
            if (node->parent) result.push_back(std::minmax({node->value, node->parent->value}));
        std::sort(result.begin(), result.end());
        return result;
    }

    //   3
    //   ├── 4
    //   └── 2
    void print() const {
        std::cout << "    " << root_->value << "\n";
        printRec(root_, "    ");
    }
};
