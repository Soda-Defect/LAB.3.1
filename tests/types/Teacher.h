#ifndef TEACHER_H
#define TEACHER_H

#include <complex>
#include <iomanip>
#include <sstream>
#include <tuple>

struct Teacher {
    int id = 0;
    std::string name, birthDate, subject;
    bool operator==(const Teacher &b) const {
        return std::tie(id, name, birthDate, subject) ==
               std::tie(b.id, b.name, b.birthDate, b.subject);
    }
    bool operator<(const Teacher &b) const {
        return std::tie(id, name, birthDate, subject) <
               std::tie(b.id, b.name, b.birthDate, b.subject);
    }
};
inline std::ostream &operator<<(std::ostream &s, const Teacher &v) {
    return s << v.id << ' ' << std::quoted(v.name) << ' ' << std::quoted(v.birthDate) << ' '
             << std::quoted(v.subject);
}
inline std::istream &operator>>(std::istream &s, Teacher &v) {
    return s >> v.id >> std::quoted(v.name) >> std::quoted(v.birthDate) >> std::quoted(v.subject);
}

#endif