#pragma once

#include <iostream>
#include <vector>
#include <string>
#include <stdexcept> // std::out_of_range
#include <algorithm> // std::min
#include <limits>    // std::numeric_limits — "бесконечность" в tournamentSortSimple

// =========================================================================
// ЗАДАЧА 4. БИНАРНОЕ ДЕРЕВО НА МАССИВЕ
// =========================================================================
//
//   а) структура             — data_ и формулы индексов (ниже)
//   б) добавление            — insert
//   в) удаление              — remove
//   г) элемент по индексу    — get, left, right, parent
//   д) турнирная сортировка  — tournamentSort (в дереве номера участников,
//                              любой тип, устойчивая) и tournamentSortSimple
//                              (в дереве сами числа, только для чисел)
//
//   + пирамидальная сортировка — heapSort (пирамида прямо в массиве)
//
// То же дерево, что в задаче 1 (вставка по уровням, дерево всегда полное),
// но вместо узлов с указателями left/right все значения лежат подряд
// в одном массиве — ПО УРОВНЯМ, сверху вниз и слева направо:
//
//              1              индекс:   0  1  2  3  4  5  6
//            /   \            значение: 1  2  3  4  5  6  7
//           2     3
//          / \   / \          уровень 0: [0]
//         4   5 6   7         уровень 1: [1..2]
//                             уровень 2: [3..6]
//
// Указатели не нужны: связи вычисляются по индексу.
// Для узла с индексом i:
//   левый ребёнок  = 2*i + 1
//   правый ребёнок = 2*i + 2
//   родитель       = (i - 1) / 2      (для i > 0, деление целое)
// Ребёнок существует, только если его индекс < size().
//
// Почему формулы верны: на уровне k ровно 2^k узлов, и каждый узел уровня
// даёт двух детей на следующем уровне, в том же порядке слева направо.
// Перед узлом i стоят i узлов, у каждого по два ребёнка, — значит, перед
// детьми узла i стоят 2*i детей других узлов плюс корень (у него нет
// родителя). Отсюда левый ребёнок на месте 2*i + 1, правый — сразу за ним.
//
// Работает это только для ПОЛНОГО дерева (без дырок): дырка в середине
// сдвинула бы все индексы. Поэтому вставка и удаление здесь те же, что
// в задаче 1, — они как раз сохраняют дерево полным.
//
// Память освобождает std::vector, поэтому деструктор не нужен,
// а копирование безопасно (копируется весь массив).

template <typename T>
class ArrayBinaryTree {
private:
    std::vector<T> data_;

    static size_t leftIndex(size_t i)   { return 2 * i + 1; }
    static size_t rightIndex(size_t i)  { return 2 * i + 2; }
    static size_t parentIndex(size_t i) { return (i - 1) / 2; }

    bool exists(size_t i) const { return i < data_.size(); }

    // Бросает исключение, если узла [i] нет. what — имя метода для сообщения.
    void requireNode(size_t i, const std::string& what) const {
        if (!exists(i)) {
            throw std::out_of_range(what + ": нет узла с индексом " + std::to_string(i)
                                    + " (size = " + std::to_string(data_.size()) + ")");
        }
    }

public:
    size_t size() const { return data_.size(); }
    bool empty() const { return data_.empty(); }

    // Доступ к связям снаружи — для тестов и печати.
    // Возвращают false, если такого узла нет.
    bool hasLeft(size_t i) const  { return exists(leftIndex(i)); }
    bool hasRight(size_t i) const { return exists(rightIndex(i)); }

    // ---------------------------------------------------------------
    // ДОБАВЛЕНИЕ
    // ---------------------------------------------------------------
    // В задаче 1 мы искали обходом в ширину первый узел со свободным
    // местом. В массиве это место всегда одно и то же — индекс size():
    // следующая ячейка после последнего узла. Поэтому вставка — это
    // просто push_back, O(1) вместо O(n).
    //
    // Пример: в дереве 1..6 следующий индекс 6, его родитель (6-1)/2 = 2,
    // то есть узел 3, и 6 = 2*2 + 2 — правый ребёнок. Как и в задаче 1.
    void insert(const T& value) {
        data_.push_back(value);
    }

    // ---------------------------------------------------------------
    // ПОИСК
    // ---------------------------------------------------------------
    // Правила "меньше — влево" здесь нет, поэтому смотрим все узлы.
    // Порядок массива и есть порядок обхода в ширину, так что первый
    // найденный индекс — тот же узел, что нашёл бы BFS в задаче 1.
    //
    // Возвращает индекс или size(), если значения нет.
    size_t find(const T& value) const {
        for (size_t i = 0; i < data_.size(); ++i) {
            if (data_[i] == value) return i;
        }
        return data_.size();
    }

    bool contains(const T& value) const { return find(value) != data_.size(); }

    // ---------------------------------------------------------------
    // УДАЛЕНИЕ ПО ЗНАЧЕНИЮ
    // ---------------------------------------------------------------
    // Тот же приём, что в задаче 1:
    // 1) находим первый (по уровням) узел с нужным значением;
    // 2) последний узел дерева — это просто последний элемент массива;
    // 3) переносим его значение в удаляемый узел;
    // 4) убираем последний элемент (pop_back).
    // Дерево остаётся полным: исчезает только последняя ячейка.
    //
    // В задаче 1 для шагов 1-2 нужен был обход всего дерева с очередью
    // и запоминание родителя. Здесь родителя искать не нужно: убрать
    // последний элемент массива — значит "отцепить" его от родителя.
    bool remove(const T& value) {
        size_t i = find(value);
        if (i == data_.size()) return false;

        data_[i] = data_.back();
        data_.pop_back();
        return true;
    }

    // ---------------------------------------------------------------
    // ВОЗВРАТ ЭЛЕМЕНТА ПО ИНДЕКСУ
    // ---------------------------------------------------------------
    // get(i)    — значение самого узла [i];
    // left(i)   — значение его левого ребёнка  [2i+1];
    // right(i)  — значение его правого ребёнка [2i+2];
    // parent(i) — значение его родителя        [(i-1)/2].
    //
    // Все за O(1): индекс считается по формуле, искать ничего не нужно.
    // Если узла нет (индекс >= size(), у узла нет такого ребёнка, или
    // у корня просят родителя) — бросаем std::out_of_range, как vector::at.
    //
    // Возвращаем const T& — ссылку на элемент внутри массива без копирования.
    // const запрещает менять значение через неё: иначе можно было бы
    // записать что угодно в середину дерева в обход insert/remove.

    const T& get(size_t i) const {
        requireNode(i, "get");
        return data_[i];
    }

    const T& left(size_t i) const {
        requireNode(i, "left");
        if (!hasLeft(i)) {
            throw std::out_of_range("left: у узла [" + std::to_string(i) + "] нет левого ребёнка");
        }
        return data_[leftIndex(i)];
    }

    const T& right(size_t i) const {
        requireNode(i, "right");
        if (!hasRight(i)) {
            throw std::out_of_range("right: у узла [" + std::to_string(i) + "] нет правого ребёнка");
        }
        return data_[rightIndex(i)];
    }

    const T& parent(size_t i) const {
        requireNode(i, "parent");
        if (i == 0) {
            throw std::out_of_range("parent: у корня [0] нет родителя");
        }
        return data_[parentIndex(i)];
    }

    // =================================================================
    // ОБХОДЫ (те же 6, что в задаче 2)
    // =================================================================
    // Рекурсия та же, только вместо указателя на узел передаём индекс,
    // вместо node->left — leftIndex(i), а вместо проверки на nullptr —
    // проверку, что индекс не вышел за размер массива.

    // 1. Левый прямой: Корень -> Лево -> Право      1 2 4 5 3 6 7
    std::vector<T> preOrderLeft() const {
        std::vector<T> result;
        preOrderLeftRec(0, result);
        return result;
    }

    // 2. Левый обратный: Лево -> Право -> Корень    4 5 2 6 7 3 1
    std::vector<T> postOrderLeft() const {
        std::vector<T> result;
        postOrderLeftRec(0, result);
        return result;
    }

    // 3. Правый прямой: Корень -> Право -> Лево     1 3 7 6 2 5 4
    std::vector<T> preOrderRight() const {
        std::vector<T> result;
        preOrderRightRec(0, result);
        return result;
    }

    // 4. Правый обратный: Право -> Лево -> Корень   7 6 3 5 4 2 1
    std::vector<T> postOrderRight() const {
        std::vector<T> result;
        postOrderRightRec(0, result);
        return result;
    }

    // 5. Обход в ширину                             1 2 3 4 5 6 7
    // Массив уже хранится по уровням, поэтому очередь не нужна:
    // обход в ширину — это просто массив слева направо.
    std::vector<T> levelOrder() const {
        return data_;
    }

    // 6. Обратный обход в ширину: уровни СНИЗУ ВВЕРХ,
    //    внутри уровня слева направо                4 5 6 7 2 3 1
    //
    // Уровень k занимает индексы [2^k - 1, 2^(k+1) - 2]. Собираем
    // начала уровней, а потом идём по ним с последнего к первому.
    // Последний уровень может быть неполным — обрезаем его по size().
    std::vector<T> reverseLevelOrder() const {
        std::vector<T> result;
        std::vector<size_t> levelStarts;
        for (size_t start = 0; start < data_.size(); start = 2 * start + 1) {
            levelStarts.push_back(start); // 0, 1, 3, 7, 15, ...
        }

        for (size_t k = levelStarts.size(); k-- > 0; ) {
            size_t begin = levelStarts[k];
            size_t end = std::min(2 * begin + 1, data_.size()); // начало следующего уровня
            for (size_t i = begin; i < end; ++i) {
                result.push_back(data_[i]);
            }
        }
        return result;
    }

    // ---------------------------------------------------------------
    // ПЕЧАТЬ
    // ---------------------------------------------------------------

    // Печать результата любого обхода: "1 2 3" или "(дерево пустое)"
    static void printVector(const std::vector<T>& values) {
        if (values.empty()) {
            std::cout << "(дерево пустое)\n";
            return;
        }
        for (const T& v : values) std::cout << v << " ";
        std::cout << "\n";
    }

    void printLevelOrder() const {
        printVector(levelOrder());
    }

    // Массив вместе со связями каждого узла:
    //   [1] = 2   родитель [0] = 1, left [3] = 4, right [4] = 5
    void printArray() const {
        if (data_.empty()) {
            std::cout << "(дерево пустое)\n";
            return;
        }
        for (size_t i = 0; i < data_.size(); ++i) {
            std::cout << "  [" << i << "] = " << data_[i] << "   ";
            if (i == 0) std::cout << "корень";
            else std::cout << "родитель [" << parentIndex(i) << "] = " << data_[parentIndex(i)];
            if (hasLeft(i))  std::cout << ", left [" << leftIndex(i) << "] = " << data_[leftIndex(i)];
            if (hasRight(i)) std::cout << ", right [" << rightIndex(i) << "] = " << data_[rightIndex(i)];
            std::cout << "\n";
        }
    }

    // =================================================================
    // ТУРНИРНАЯ СОРТИРОВКА
    // =================================================================
    // Идея — турнир на выбывание:
    //   * элементы массива — участники, они стоят в ЛИСТЬЯХ дерева;
    //   * каждый внутренний узел — "матч" двух детей, в нём записан
    //     победитель, то есть МЕНЬШИЙ из двух;
    //   * в корне оказывается победитель всего турнира — минимум.
    //
    // Дерево — то же полное дерево на массиве с теми же формулами.
    // Для n участников в нём 2n - 1 узлов:
    //   [0 .. n-2]     — матчи (у каждого ровно два ребёнка);
    //   [n-1 .. 2n-2]  — листья, участник j стоит в [n-1 + j].
    //
    // Пример: [5, 3, 8, 1, 9], n = 5, узлов 9:
    //
    //                  1            [0]       победитель турнира
    //               /     \         (справа — индексы в массиве)
    //              1       3        [1] [2]
    //             / \     / \       матч [1]: 1 против 5, матч [2]: 3 против 8
    //            1   5   3   8      [3] [4] [5] [6]
    //           / \                 матч [3]: 1 против 9
    //          1   9                [7] [8]
    //
    //   листья: [4]=5  [5]=3  [6]=8  [7]=1  [8]=9   (участники 0..4)
    //
    // Алгоритм:
    // 1) Расставляем участников по листьям и разыгрываем все матчи
    //    снизу вверх (от [n-2] к [0]) — в корне минимум.
    // 2) n раз:
    //    а) забираем победителя из корня в ответ;
    //    б) его лист помечаем "выбыл";
    //    в) переигрываем ТОЛЬКО матчи на пути от этого листа к корню
    //       (идём по parent). Остальные матчи не изменились.
    //    Теперь в корне следующий по величине элемент.
    //
    // В узлах храним не значения, а НОМЕР участника-победителя: так
    // в шаге (б) мы знаем, какой лист выбивать. NONE — "выбыл".
    //
    // Сложность: построение — n - 1 матчей, каждый из n раундов —
    // не больше высоты дерева ~ log2(2n) матчей. Итого O(n log n).
    // Дополнительная память O(n): дерево из 2n - 1 номеров.
    //
    // При равенстве побеждает участник с меньшим номером (стоявший в массиве
    // раньше), поэтому равные элементы сохраняют исходный порядок —
    // сортировка устойчивая. "Побеждает левый ребёнок" для этого не годится:
    // если n не степень двойки, листья лежат на двух уровнях, и, например,
    // при n = 3 участник 0 оказывается в ПРАВОМ поддереве корня ([2]),
    // а участники 1 и 2 — в левом ([3], [4]).
    //
    // trace = true печатает дерево после построения и после каждого раунда.
    static void tournamentSort(std::vector<T>& arr, bool trace = false) {
        const size_t n = arr.size();
        if (n < 2) return;

        const size_t NONE = static_cast<size_t>(-1);
        std::vector<size_t> tree(2 * n - 1);

        // Матч: возвращает номер победителя из двух (или NONE, если оба выбыли).
        // При равенстве побеждает меньший номер — тот, кто раньше в массиве.
        auto play = [&](size_t a, size_t b) {
            if (a == NONE) return b;
            if (b == NONE) return a;
            if (arr[b] < arr[a]) return b;
            if (arr[a] < arr[b]) return a;
            return std::min(a, b);
        };

        // ---- 1) Листья и первый розыгрыш всех матчей ----
        for (size_t j = 0; j < n; ++j) {
            tree[n - 1 + j] = j;
        }
        for (size_t i = n - 1; i-- > 0; ) {           // i = n-2, ..., 0
            tree[i] = play(tree[leftIndex(i)], tree[rightIndex(i)]);
        }
        if (trace) {
            std::cout << "  построили турнир, победитель " << arr[tree[0]] << ":\n";
            printTournament(tree, arr);
        }

        // ---- 2) n раундов: забираем победителя и переигрываем его путь ----
        std::vector<T> sorted;
        sorted.reserve(n);
        for (size_t round = 1; round <= n; ++round) {
            size_t winner = tree[0];
            sorted.push_back(arr[winner]);

            size_t pos = n - 1 + winner;  // лист победителя
            tree[pos] = NONE;             // выбыл
            while (pos > 0) {
                pos = parentIndex(pos);
                tree[pos] = play(tree[leftIndex(pos)], tree[rightIndex(pos)]);
            }

            if (trace) {
                std::cout << "  раунд " << round << ": забрали " << arr[winner];
                if (tree[0] != NONE) std::cout << ", новый победитель " << arr[tree[0]];
                std::cout << "\n";
                printTournament(tree, arr);
            }
        }

        arr = sorted;
    }

    // -----------------------------------------------------------------
    // ТУРНИРНАЯ СОРТИРОВКА — УПРОЩЁННЫЙ ВАРИАНТ
    // -----------------------------------------------------------------
    // Тот же турнир, но в дереве лежат САМИ ЧИСЛА, а не номера участников:
    //   листья [n-1 .. 2n-2] — числа массива, матчи [0 .. n-2] — минимум детей.
    // Выбывший лист помечаем "бесконечностью" INF — самым большим числом
    // типа T. INF проигрывает любому настоящему числу.
    //
    // Без номеров мы не знаем сразу, в каком листе победитель. Находим
    // спуском от корня: каждый матч равен одному из детей, поэтому идём
    // в ребёнка с тем же числом, пока не дойдём до листа. Это ещё ~log2 n
    // шагов за раунд, сложность остаётся O(n log n).
    //
    // Пример [5, 3, 8, 1, 9], раунд 1: в корне 1, спуск [0] -> [1] -> [3] -> [7]
    // (везде 1), tree[7] = INF, путь вверх: [3] = 9, [1] = 5, [0] = 3.
    //
    // Ограничения по сравнению с tournamentSort:
    //   * только числовые T — нужна std::numeric_limits<T>::max();
    //   * неустойчивая: при равных детях спускаемся влево, а это не обязательно
    //     лист того, кто стоял в массиве раньше (для чисел это не видно).
    // Если в данных есть само INF (например, INT_MAX), ответ всё равно верный:
    // INF попадает в корень, только когда все оставшиеся числа равны INF.
    //
    // trace = true печатает дерево после построения и после каждого раунда.
    static void tournamentSortSimple(std::vector<T>& arr, bool trace = false) {
        static_assert(std::numeric_limits<T>::is_specialized,
                      "tournamentSortSimple работает только с числами: нужна numeric_limits<T>::max()");
        const size_t n = arr.size();
        if (n < 2) return;
        const T INF = std::numeric_limits<T>::max();

        std::vector<T> tree(2 * n - 1);

        // ---- 1) Листья и первый розыгрыш всех матчей ----
        for (size_t j = 0; j < n; ++j) {
            tree[n - 1 + j] = arr[j];
        }
        for (size_t i = n - 1; i-- > 0; ) {           // i = n-2, ..., 0
            tree[i] = std::min(tree[leftIndex(i)], tree[rightIndex(i)]);
        }
        if (trace) {
            std::cout << "  построили турнир, победитель " << tree[0] << ":\n";
            printTournamentSimple(tree);
        }

        // ---- 2) n раундов ----
        for (size_t k = 0; k < n; ++k) {
            T winner = tree[0];
            arr[k] = winner;  // можно писать сразу: в дереве свои копии чисел

            // Спуск от корня к листу победителя: идём в ребёнка с тем же числом
            size_t pos = 0;
            while (pos < n - 1) {                     // pos < n-1 — это матч, не лист
                pos = (tree[leftIndex(pos)] == winner) ? leftIndex(pos) : rightIndex(pos);
            }
            tree[pos] = INF;                          // выбыл

            // Переигрываем только путь от этого листа к корню
            while (pos > 0) {
                pos = parentIndex(pos);
                tree[pos] = std::min(tree[leftIndex(pos)], tree[rightIndex(pos)]);
            }

            if (trace) {
                std::cout << "  раунд " << k + 1 << ": забрали " << winner;
                if (k + 1 < n) std::cout << ", новый победитель " << tree[0];
                std::cout << "\n";
                printTournamentSimple(tree);
            }
        }
    }

    // =================================================================
    // ПИРАМИДАЛЬНАЯ СОРТИРОВКА (heap sort)
    // =================================================================
    // Пирамида (куча, max-heap) — это наше полное дерево на массиве
    // с одним дополнительным правилом:
    //
    //     каждый РОДИТЕЛЬ >= своих ДЕТЕЙ
    //
    // Отсюда главное свойство: в корне [0] лежит МАКСИМУМ всего массива.
    //
    //   массив [9, 5, 8, 1, 3] — это пирамида:
    //
    //            9          [0]     9 >= 5 и 9 >= 8
    //          /   \        (справа — индексы в массиве)
    //         5     8       [1] [2] 5 >= 1 и 5 >= 3
    //        / \            у 8 детей нет: 2*2+1 = 5 >= n
    //       1   3           [3] [4]
    //
    // В отличие от турнирной сортировки, отдельного дерева нет: пирамида
    // строится ПРЯМО В САМОМ МАССИВЕ, дополнительной памяти O(1).
    //
    // Единственная вспомогательная операция — siftDown ("просеивание вниз"):
    // если узел меньше кого-то из детей, меняем его с БОЛЬШИМ ребёнком
    // и продолжаем ниже, пока узел не станет >= детей или не станет листом.
    //
    // Алгоритм — два этапа:
    //
    // 1) ПОСТРОЕНИЕ ПИРАМИДЫ. Листья (индексы n/2 .. n-1) уже пирамиды
    //    сами по себе — у них нет детей. Поэтому просеиваем только узлы
    //    с детьми, от последнего (n/2 - 1) к корню. Снизу вверх — чтобы
    //    к моменту просеивания узла оба его поддерева уже были пирамидами.
    //
    // 2) СОРТИРОВКА. Массив делится на две части:
    //        [ пирамида .......... | отсортированный хвост ]
    //    Повторяем, пока в пирамиде больше одного элемента:
    //      а) максимум лежит в [0] — меняем его с ПОСЛЕДНИМ элементом
    //         пирамиды. Максимум встал на своё место в хвосте;
    //      б) пирамида стала на 1 меньше;
    //      в) в корне теперь случайный элемент — просеиваем его вниз,
    //         и пирамида снова правильная, в корне следующий максимум.
    //
    // Пример [5, 3, 8, 1, 9]:
    //   построение:  просеять [1]=3: дети 1, 9 -> меняем с 9  -> [5, 9, 8, 1, 3]
    //                просеять [0]=5: дети 9, 8 -> меняем с 9  -> [9, 5, 8, 1, 3]
    //                                дальше 5 >= 1, 3 — стоп
    //   сортировка:  9 <-> 3, просеять 3      -> [8, 5, 3, 1 | 9]
    //                8 <-> 1, просеять 1      -> [5, 1, 3 | 8, 9]
    //                5 <-> 3, просеять 3      -> [3, 1 | 5, 8, 9]
    //                3 <-> 1                  -> [1 | 3, 5, 8, 9]
    //   результат:   [1, 3, 5, 8, 9]
    //
    // Сложность: построение O(n), каждый из n-1 шагов сортировки — одно
    // просеивание не глубже высоты дерева (~log2 n). Итого O(n log n),
    // в лучшем, среднем и худшем случае. Память O(1). Неустойчивая:
    // обмен с последним элементом может переставить равные элементы.
    //
    // От T нужен только operator< . trace = true печатает шаги.
    static void heapSort(std::vector<T>& arr, bool trace = false) {
        const size_t n = arr.size();
        if (n < 2) return;

        // ---- 1) Построение пирамиды: просеиваем узлы n/2-1, ..., 0 ----
        for (size_t i = n / 2; i-- > 0; ) {
            siftDown(arr, i, n);
        }
        if (trace) {
            std::cout << "  построили пирамиду, максимум " << arr[0] << ":\n";
            printHeap(arr, n);
        }

        // ---- 2) Сортировка: корень в конец, пирамида меньше, просеять ----
        for (size_t heapSize = n; heapSize > 1; --heapSize) {
            size_t last = heapSize - 1;          // последний элемент пирамиды
            std::swap(arr[0], arr[last]);        // максимум -> на своё место
            siftDown(arr, 0, last);              // пирамида теперь [0 .. last-1]

            if (trace) {
                std::cout << "  " << arr[last] << " -> на место [" << last
                          << "], просеяли новый корень:\n";
                printHeap(arr, last);
            }
        }
    }

private:
    // Просеивание вниз в пирамиде arr[0 .. size-1], начиная с узла i.
    // Пока у узла есть ребёнок больше него — меняем узел с БОЛЬШИМ из детей
    // и спускаемся туда. Берём именно больший: он станет родителем другого
    // ребёнка, и правило "родитель >= детей" должно выполниться и для него.
    static void siftDown(std::vector<T>& arr, size_t i, size_t size) {
        while (true) {
            size_t largest = i;
            size_t left = leftIndex(i);
            size_t right = rightIndex(i);

            if (left < size && arr[largest] < arr[left])   largest = left;
            if (right < size && arr[largest] < arr[right]) largest = right;

            if (largest == i) return;            // узел >= детей (или лист) — стоп

            std::swap(arr[i], arr[largest]);
            i = largest;                         // продолжаем ниже
        }
    }

    // Печать для trace: пирамида по уровням и отсортированный хвост
    static void printHeap(const std::vector<T>& arr, size_t heapSize) {
        for (size_t begin = 0; begin < heapSize; begin = 2 * begin + 1) {
            size_t end = std::min(2 * begin + 1, heapSize);
            std::cout << "    ";
            for (size_t i = begin; i < end; ++i) std::cout << arr[i] << " ";
            std::cout << "\n";
        }
        std::cout << "    массив: [";
        for (size_t i = 0; i < arr.size(); ++i) {
            if (i == heapSize) std::cout << "| ";
            std::cout << arr[i] << (i + 1 < arr.size() ? " " : "");
        }
        std::cout << "]\n";
    }

    // Печать упрощённого турнирного дерева по уровням: число или "-" (INF)
    static void printTournamentSimple(const std::vector<T>& tree) {
        const T INF = std::numeric_limits<T>::max();
        for (size_t begin = 0; begin < tree.size(); begin = 2 * begin + 1) {
            size_t end = std::min(2 * begin + 1, tree.size());
            std::cout << "    ";
            for (size_t i = begin; i < end; ++i) {
                if (tree[i] == INF) std::cout << "- ";
                else std::cout << tree[i] << " ";
            }
            std::cout << "\n";
        }
    }

    // Печать турнирного дерева по уровням: значение победителя или "-"
    static void printTournament(const std::vector<size_t>& tree, const std::vector<T>& arr) {
        const size_t NONE = static_cast<size_t>(-1);
        for (size_t begin = 0; begin < tree.size(); begin = 2 * begin + 1) {
            size_t end = std::min(2 * begin + 1, tree.size());
            std::cout << "    ";
            for (size_t i = begin; i < end; ++i) {
                if (tree[i] == NONE) std::cout << "- ";
                else std::cout << arr[tree[i]] << " ";
            }
            std::cout << "\n";
        }
    }

    // ------------- Рекурсивные части обходов в глубину -------------
    // Схема та же, что в задаче 2:
    //   если узла нет (индекс за пределами массива) — выходим;
    //   иначе в нужном порядке: записать корень / обойти левое / обойти правое.

    void preOrderLeftRec(size_t i, std::vector<T>& result) const {
        if (!exists(i)) return;
        result.push_back(data_[i]);              // Корень
        preOrderLeftRec(leftIndex(i), result);   // Лево
        preOrderLeftRec(rightIndex(i), result);  // Право
    }

    void postOrderLeftRec(size_t i, std::vector<T>& result) const {
        if (!exists(i)) return;
        postOrderLeftRec(leftIndex(i), result);  // Лево
        postOrderLeftRec(rightIndex(i), result); // Право
        result.push_back(data_[i]);              // Корень
    }

    void preOrderRightRec(size_t i, std::vector<T>& result) const {
        if (!exists(i)) return;
        result.push_back(data_[i]);              // Корень
        preOrderRightRec(rightIndex(i), result); // Право
        preOrderRightRec(leftIndex(i), result);  // Лево
    }

    void postOrderRightRec(size_t i, std::vector<T>& result) const {
        if (!exists(i)) return;
        postOrderRightRec(rightIndex(i), result); // Право
        postOrderRightRec(leftIndex(i), result);  // Лево
        result.push_back(data_[i]);               // Корень
    }
};
