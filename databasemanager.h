#pragma once
#include <QObject>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>
#include <QTimer>
#include "user.h"

struct Product {
    int id;
    QString name;
    double price;
    int quantity;
};


class DatabaseManager : public QObject
{
    Q_OBJECT
public:
    explicit DatabaseManager(QObject *parent = nullptr);
    ~DatabaseManager();
    QList<User> getAllUsers();
    User getUserByPin(const QString &pin);
    
    void addDefaultUsers();
    bool addProduct(const Product &product);
    bool updateProduct(const Product &product);
    bool deleteProduct(int id);
    QList<Product> getAllProducts();

    void backupDatabaseToOneDrive(); // OneDrive backup

    bool updateQuantity(int id, int newQuantity);


private:
    QSqlDatabase db;
    void initDatabase();
};
