#ifndef BINARYTREEALGORITHMS_H
#define BINARYTREEALGORITHMS_H

#include <utility>

inline std::string ResolvePath(const std::string &base, const std::string &relative) {
    std::string path = relative.size() && relative[0] == '/'
                            ? ""
                            : (base.empty() ? "" : ResolvePath("", base));
    const std::string s = TreeFormat::Normalize(relative);
    std::size_t begin = 0;
    while (begin <= s.size()) {
        auto end = s.find('/', begin);
        if (end == std::string::npos)
            end = s.size();
        const std::string part = s.substr(begin, end - begin);
        if (part == "..") {
            if (path.empty())
                throw PathException("Нельзя перейти выше корня");
            path.pop_back();
        } else if (part != "." && !part.empty())
            for (char c : part) {
                if (c != 'L' && c != 'R')
                    throw PathException("Путь должен содержать Л, П (L, R), / и ..");
                path += c;
            }
        if (end == s.size())
            break;
        begin = end + 1;
    }
    return path;
}

#endif
