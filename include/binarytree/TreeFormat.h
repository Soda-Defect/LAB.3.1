#ifndef TREEFORMAT_H
#define TREEFORMAT_H

#include "TraversalOrder.h"

struct TreeFormat {
    char open[3]{}, token[3]{}, close[3]{};
    static std::string Normalize(const std::string &s) {
        std::string result;
        result.reserve(s.size());
        for (std::size_t i = 0; i < s.size(); ++i) {
            if (s.compare(i, 2, "К") == 0) {
                result += 'K';
                ++i;
            } else if (s.compare(i, 2, "Л") == 0) {
                result += 'L';
                ++i;
            } else if (s.compare(i, 2, "П") == 0) {
                result += 'R';
                ++i;
            } else {
                result += s[i];
            }
        }
        return result;
    }
    explicit TreeFormat(const std::string &input) {
        const std::string s = Normalize(input);
        if (s.size() != 9)
            throw ParseException("Формат должен содержать три группы, например {К}(Л)[П]");
        std::string remaining = "KLR";
        for (int i = 0; i < 3; ++i) {
            open[i] = s[i * 3];
            token[i] = s[i * 3 + 1];
            close[i] = s[i * 3 + 2];
            auto delimiter = [](char c) {
                return std::string("{}[]()<>").find(c) != std::string::npos;
            };
            if (!delimiter(open[i]) || !delimiter(close[i]))
                throw ParseException("Используйте скобки {} [] () <>");
            const auto position = remaining.find(token[i]);
            if (position == std::string::npos)
                throw ParseException("Формат должен содержать К, Л и П ровно по одному разу");
            remaining.erase(position, 1);
        }
    }
    static std::string ForOrder(TraversalOrder order) {
        std::string s;
        for (char c : OrderTokens(order)) {
            s += '(';
            s += c;
            s += ')';
        }
        return s;
    }
};

#endif
