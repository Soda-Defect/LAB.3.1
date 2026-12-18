#ifndef STUDENT_H
#define STUDENT_H

#include <complex>
#include <iomanip>
#include <sstream>
#include <tuple>

struct Student {
    int id = 0;
    std::string name, birthDate, group;
    bool operator==(const Student &b) const {
        return std::tie(id, name, birthDate, group) == std::tie(b.id, b.name, b.birthDate, b.group);
    }
    bool operator<(const Student &b) const {
        return std::tie(id, name, birthDate, group) < std::tie(b.id, b.name, b.birthDate, b.group);
    }
};

inline std::ostream &operator<<(std::ostream &s, const Student &v) {
    return s << v.id << ' ' << std::quoted(v.name) << ' ' << std::quoted(v.birthDate) << ' '
             << std::quoted(v.group);
}
inline std::istream &operator>>(std::istream &s, Student &v) {
    return s >> v.id >> std::quoted(v.name) >> std::quoted(v.birthDate) >> std::quoted(v.group);
}

#endif