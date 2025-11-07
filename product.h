#ifndef PRODUCT_H
#define PRODUCT_H

#include <QString>

struct Product
{
    int id = -1;
    QString name;
    double price = 0.0;
    int quantity = 0;

    Product() = default;

    Product(int id, const QString &name, double price, int quantity)
        : id(id), name(name), price(price), quantity(quantity) {}

    bool isValid() const { return id != -1 && !name.isEmpty(); }
};

#endif // PRODUCT_H
