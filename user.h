#ifndef USER_H
#define USER_H

#include <QString>

struct User {
    QString name;
    QString pin;
    QString role;
    bool isLoggedIn = false;
    int id = -1;

    User() = default;
    User(const QString &name, int id) : name(name), id(id) {}

    bool isValid() const { return id != -1; }
};

#endif // USER_H
