#include <algorithm>
#include <iostream>
#include <map>
#include <string>
#include <vector>

namespace NSuffixTree {

// Суффиксное дерево на базе алгоритма Укконена (Гасфилд, гл. 6).
// По лекциям суффиксное дерево — это сжатый trie для всех суффиксов строки
// с уникальным сентинелом '$' в конце, чтобы число листьев равнялось длине строки.
//
// Для линеаризации циклической строки s длины n (Гасфилд, разд. 7.13)
// строим дерево для строки s + s + '$'.
// Сентинел имеет код 127 — он больше любого печатного ASCII-символа (32..126),
// поэтому при спуске по минимальному ребру мы никогда не уйдём в '$' раньше глубины n.
class SuffixTree {
private:
    static constexpr int INF = 1000000000; // Бесконечный правый конец для листовых рёбер
    static constexpr char SENTINEL = 127;  // Уникальный символ-сентинел (> всех символов ASCII)

    struct Node {
        int start;                 // Начало метки входящего ребра в строке text
        int end;                   // Конец метки (включительно); у листа равен INF
        int suffixLink;            // Суффиксная ссылка: из v(x*alpha) в v(alpha)
        std::map<char, int> edges; // Переходы по первому символу ребра (отсортированы по возрастанию)

        Node(int s, int e, int link = 0)
            : start(s), end(e), suffixLink(link) {}
    };

    int n;                  // Длина исходной циклической строки
    std::string text;       // Строка s + s + SENTINEL длины 2n + 1
    std::vector<Node> nodes;

    // Активная точка и состояние алгоритма Укконена:
    int root = 0;           // Корень дерева (всегда индекс 0)
    int activeNode = 0;     // Текущая вершина, из которой продлеваем суффикс
    int activeEdge = -1;    // Индекс в text первого символа активного ребра
    int activeLength = 0;   // Сколько символов пройдено вдоль активного ребра
    int remaining = 0;      // Сколько суффиксов ещё нужно вставить в текущей фазе
    int currentEnd = -1;    // Глобальный правый конец всех листьев (номер текущей фазы)

    int CreateNode(int start, int end) {
        int id = nodes.size();
        nodes.emplace_back(start, end, root);
        return id;
    }

    // Длина метки входящего ребра вершины v.
    // Для листа nodes[v].end == INF, поэтому min даёт currentEnd (трюк «раз лист, всегда лист»).
    int EdgeLen(int v) const {
        return std::min(currentEnd, nodes[v].end) - nodes[v].start + 1;
    }

    // Фаза алгоритма Укконена: добавляем в дерево символ text[phase].
    void Extend(int phase) {
        // Правило 1: все уже существующие листья автоматически удлиняются на 1 символ.
        currentEnd = phase;
        ++remaining;

        // Последняя созданная в этой фазе внутренняя вершина, ждущая суффиксную ссылку.
        int lastNewNode = -1;

        while (remaining > 0) {
            if (activeLength == 0) {
                activeEdge = phase;
            }

            char edgeChar = text[activeEdge];
            auto it = nodes[activeNode].edges.find(edgeChar); // it = iterator

            if (it == nodes[activeNode].edges.end()) {
                // Правило 2 (без расщепления): ребра по edgeChar нет — создаём лист.
                int leaf = CreateNode(phase, INF); // сразу до $ добавляем
                nodes[activeNode].edges[edgeChar] = leaf; 
                // теперь знаем, что из activeNode есть ребро с первой 
                // буквой edgeChar, и оно ведёт в leaf (новосозданная нода)

                if (lastNewNode != -1) {
                    nodes[lastNewNode].suffixLink = activeNode;
                    lastNewNode = -1;
                }
            } else {
                int next = it->second;

                // Трюк skip/count: если activeLength >= длины ребра, перепрыгиваем его целиком.
                int len = EdgeLen(next);
                if (activeLength >= len) {
                    activeEdge += len;
                    activeLength -= len;
                    activeNode = next;
                    continue;
                }

                // Правило 3 (стоп-правило): нужный символ уже есть на ребре —
                // значит текущий и все более короткие суффиксы фазы уже в дереве.
                // (при activeLength == 0 (edgeChar == text[phase]) проверка всегда TRUE)
                if (text[nodes[next].start + activeLength] == text[phase]) { 
                    if (lastNewNode != -1) {
                        nodes[lastNewNode].suffixLink = activeNode;
                        lastNewNode = -1;
                    }
                    ++activeLength;
                    break; // remaining НЕ минусанулся
                }

                // Правило 2 (с расщеплением ребра): вставляем внутреннюю вершину split
                // и подвешиваем к ней новый лист и оставшуюся часть старого ребра.
                int split = CreateNode(nodes[next].start, nodes[next].start + activeLength - 1);
                // -1, т.к. [start, end] - значит, если activeLength = 1, нам нужно взять не [start, start+1],
                // а [start,start] - один символ
                nodes[activeNode].edges[edgeChar] = split; // заменили

                int leaf = CreateNode(phase, INF);
                nodes[split].edges[text[phase]] = leaf;

                nodes[next].start += activeLength;
                nodes[split].edges[text[nodes[next].start]] = next;

                // Проставляем суффиксную ссылку от предыдущей созданной в этой фазе вершины.
                if (lastNewNode != -1) {
                    nodes[lastNewNode].suffixLink = split;
                }
                lastNewNode = split;
            }

            --remaining;

            // Переходим к следующему (более короткому на 1 символ) суффиксу:
            if (activeNode == root && activeLength > 0) {
                --activeLength;
                activeEdge = phase - remaining + 1;
            } else if (activeNode != root) {
                activeNode = nodes[activeNode].suffixLink;
            }
        }
    }

public:
    explicit SuffixTree(const std::string& s) : n(s.size()) {
        if (n == 0) {
            return;
        }

        text.reserve(2 * n + 1);
        text += s;
        text += s;
        text += SENTINEL;

        // В суффиксном дереве строки длины M не более 2M вершин.
        nodes.reserve(2 * text.size() - 1); // так можно, т.к. не бывает строки чисто с $, иначе было бы 2*0 - 1 = -1
        nodes.emplace_back(-1, -1, 0);

        int totalLen = text.size();
        for (int phase = 0; phase < totalLen; ++phase) {
            Extend(phase);
        }
    }

    // Жадный спуск из корня по минимальному первому символу ребра до глубины n.
    // В std::map рёбра отсортированы, поэтому begin() всегда даёт минимальное ребро.
    std::string Linearize() const {
        std::string result;
        result.reserve(n);

        int v = root;
        while (static_cast<int>(result.size()) < n) {
            int next = nodes[v].edges.begin()->second;
            int take = std::min(EdgeLen(next), n - static_cast<int>(result.size()));
            result.append(text, nodes[next].start, take);
            v = next;
        }

        return result;
    }
};

} // namespace NSuffixTree

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    std::string s;
    if (!std::getline(std::cin, s)) {
        return 0;
    }
    if (!s.empty() && s.back() == '\r') {
        s.pop_back();
    }

    NSuffixTree::SuffixTree tree(s);
    std::cout << tree.Linearize() << '\n';
    return 0;
}
