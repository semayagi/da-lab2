#include <algorithm>
#include <iostream>
#include <map>
#include <string>
#include <vector>

namespace NSuffixTree {
class SuffixTree {
private:
    static constexpr int INF = 1000000000;
    static constexpr char SENTINEL = 127;

    struct Node {
        int start;
        int end;
        int suffixLink;
        std::map<char, int> edges;

        Node(int s, int e, int link = 0)
            : start(s), end(e), suffixLink(link) {}
    };

    int n;
    std::string text;
    std::vector<Node> nodes;

    int root = 0;
    int activeNode = 0;
    int activeEdge = -1;
    int activeLength = 0;
    int remaining = 0;
    int currentEnd = -1;

    int CreateNode(int start, int end) {
        int id = nodes.size();
        nodes.emplace_back(start, end, root);
        return id;
    }

    int EdgeLen(int v) const {
        return std::min(currentEnd, nodes[v].end) - nodes[v].start + 1;
    }

    void Extend(int phase) {
        currentEnd = phase;
        ++remaining;

        int lastNewNode = -1;

        while (remaining > 0) {
            if (activeLength == 0) {
                activeEdge = phase;
            }

            char edgeChar = text[activeEdge];
            auto it = nodes[activeNode].edges.find(edgeChar);

            if (it == nodes[activeNode].edges.end()) {
                int leaf = CreateNode(phase, INF);
                nodes[activeNode].edges[edgeChar] = leaf;

                if (lastNewNode != -1) {
                    nodes[lastNewNode].suffixLink = activeNode;
                    lastNewNode = -1;
                }
            } else {
                int next = it->second;

                int len = EdgeLen(next);
                if (activeLength >= len) {
                    activeEdge += len;
                    activeLength -= len;
                    activeNode = next;
                    continue;
                }

                if (text[nodes[next].start + activeLength] == text[phase]) {
                    if (lastNewNode != -1) {
                        nodes[lastNewNode].suffixLink = activeNode;
                        lastNewNode = -1;
                    }
                    ++activeLength;
                    break;
                }

                int split = CreateNode(nodes[next].start, nodes[next].start + activeLength - 1);
                nodes[activeNode].edges[edgeChar] = split;

                int leaf = CreateNode(phase, INF);
                nodes[split].edges[text[phase]] = leaf;

                nodes[next].start += activeLength;
                nodes[split].edges[text[nodes[next].start]] = next;

                if (lastNewNode != -1) {
                    nodes[lastNewNode].suffixLink = split;
                }
                lastNewNode = split;
            }

            --remaining;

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

        nodes.reserve(2 * text.size() - 1); 
        nodes.emplace_back(-1, -1, 0);

        int totalLen = text.size();
        for (int phase = 0; phase < totalLen; ++phase) {
            Extend(phase);
        }
    }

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
}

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
