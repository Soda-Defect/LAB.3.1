#ifndef TREEFORMAT_H
#define TREEFORMAT_H

#include "TraversalOrder.h"

struct TreeFormat {
    char open[3]{}, token[3]{}, close[3]{};
    static std::string Normalize(std::string s) {
        const char *from[] = {"К", "Л", "П"};
        const char to[] = {'K', 'L', 'R'};
        for (int i = 0; i < 3; ++i) {
            std::size_t p = 0;
            while ((p = s.find(from[i], p)) != std::string::npos) {
                s.replace(p, 2, 1, to[i]);
                ++p;
            }
        }
        return s;
    }
    explicit TreeFormat(const std::string &input) {
        const std::string s = Normalize(input);
        if (s.size() != 9)
            throw ParseException("Формат должен содержать три группы, например {К}(Л)[П]");
        bool k = false, l = false, r = false;
        for (int i = 0; i < 3; ++i) {
            open[i] = s[i * 3];
            token[i] = s[i * 3 + 1];
            close[i] = s[i * 3 + 2];
            auto delimiter = [](char c) {
                return std::string("{}[]()<>").find(c) != std::string::npos;
            };
            if (!delimiter(open[i]) || !delimiter(close[i]))
                throw ParseException("Используйте скобки {} [] () <>");
            bool *seen = token[i] == 'K'   ? &k
                         : token[i] == 'L' ? &l
                         : token[i] == 'R' ? &r
                                           : nullptr;
            if (!seen || *seen)
                throw ParseException("Формат должен содержать К, Л и П ровно по одному разу");
            *seen = true;
        }
    }
    static std::string CreateFormatForOrder(TraversalOrder order) {
        std::string s;
        for (char c : TraversalOrderToString(order)) {
            s += '(';
            s += c;
            s += ')';
        }
        return s;
    }
};

#endif