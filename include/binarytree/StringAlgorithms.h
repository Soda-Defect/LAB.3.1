#ifndef STRINGALGORITHMS_H
#define STRINGALGORITHMS_H

#include <utility>

inline void Expect(const std::string &s, std::size_t &pos, char ch) {
    if (pos >= s.size() || s[pos] != ch)
        throw ParseException("Неожиданный символ в байтовой позиции " + std::to_string(pos));
    ++pos;
}

inline std::string ReadLengthPrefixedField(const std::string &s, std::size_t &pos) {
    if (pos >= s.size() || !std::isdigit(static_cast<unsigned char>(s[pos])))
        throw ParseException("Ожидалась длина значения");
    std::size_t size = 0;
    while (pos < s.size() && std::isdigit(static_cast<unsigned char>(s[pos]))) {
        const unsigned digit = static_cast<unsigned>(s[pos++] - '0');
        if (size > s.size() / 10 || (size == s.size() / 10 && digit > s.size() % 10))
            throw ParseException("Длина значения слишком велика");
        size = size * 10 + digit;
    }
    Expect(s, pos, ':');
    if (size > s.size() - pos)
        throw ParseException("Значение записано не полностью");
    std::string result = s.substr(pos, size);
    pos += size;
    return result;
}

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
