#include "databasemanager.h"
#include "user.h"
#include <QFile>
#include <QDir>
#include <QDateTime>
#include <QDebug>

DatabaseManager::DatabaseManager(QObject *parent)
    : QObject(parent)
{
    db = QSqlDatabase::addDatabase("QSQLITE");
    db.setDatabaseName("inventory.db");

    if (!db.open()) {
        qWarning() << "Failed to open database:" << db.lastError();
        return;
    }

    QSqlQuery query;
    query.exec("CREATE TABLE IF NOT EXISTS products ("
               "id INTEGER PRIMARY KEY AUTOINCREMENT,"
               "name TEXT UNIQUE,"
               "price REAL,"
               "quantity INTEGER)");

    query.exec("CREATE TABLE IF NOT EXISTS users ("
               "id INTEGER PRIMARY KEY AUTOINCREMENT,"
               "name TEXT,"
               "pin TEXT UNIQUE,"
               "role TEXT)");

    addDefaultUsers();

    // ✅ Seed default products if none exist
    query.exec("SELECT COUNT(*) FROM products");
    if (query.next() && query.value(0).toInt() == 0) {
        QStringList names = {
            "Apples", "Bananas", "Oranges", "Bread", "Milk", "Eggs", "Butter",
            "Cheese", "Coffee", "Tea", "Sugar", "Flour", "Rice", "Pasta",
            "Chicken", "Beef", "Fish", "Soap", "Shampoo", "Toothpaste"
        };

        for (const QString &name : names) {
            QSqlQuery insert;
            insert.prepare("INSERT INTO products (name, price, quantity) VALUES (:name, :price, :quantity)");
            insert.bindValue(":name", name);
            insert.bindValue(":price", 100); // random price for testing
            insert.bindValue(":quantity", 10); // default stock
            insert.exec();
        }

        qDebug() << "Seeded default products.";
    }
}


DatabaseManager::~DatabaseManager()
{
    if (db.isOpen()) db.close();
}

void DatabaseManager::addDefaultUsers() {
    QSqlQuery query;
    query.exec("SELECT COUNT(*) FROM users");
    if (query.next() && query.value(0).toInt() == 0) {
        QSqlQuery insert;
        insert.prepare("INSERT INTO users (name, pin, role) VALUES (?, ?, ?)");
        insert.addBindValue("Admin");
        insert.addBindValue("1234");
        insert.addBindValue("admin");
        insert.exec();

        insert.prepare("INSERT INTO users (name, pin, role) VALUES (?, ?, ?)");
        insert.addBindValue("Employee");
        insert.addBindValue("5678");
        insert.addBindValue("employee");
        insert.exec();

        qDebug() << "Seeded default users.";
    }
}

User DatabaseManager::getUserByPin(const QString &pin)
{
    QSqlQuery query;
    query.prepare("SELECT id, name, pin, role FROM users WHERE pin = :pin");
    query.bindValue(":pin", pin);

    User user;
    if (query.exec() && query.next()) {
        user.id = query.value(0).toInt();
        user.name = query.value(1).toString();
        user.pin = query.value(2).toString();
        user.role = query.value(3).toString();
        user.isLoggedIn = true;
    }
    return user;
}


// INVENTORY FUNCTIONALITY //

/*
void DatabaseManager::initDatabase()
{
    QString dbPath = QDir::currentPath() + "/inventory.db";
    db = QSqlDatabase::addDatabase("QSQLITE");
    db.setDatabaseName(dbPath);

    if (!db.open()) {
        qDebug() << "Failed to open database:" << db.lastError().text();
        return;
    }

    QSqlQuery query;
    query.exec("CREATE TABLE IF NOT EXISTS products ("
               "id INTEGER PRIMARY KEY AUTOINCREMENT, "
               "name TEXT NOT NULL, "
               "price REAL NOT NULL, "
               "quantity INTEGER NOT NULL)");
}

bool DatabaseManager::addProduct(const Product &product)
{
    QSqlQuery query;
    query.prepare("INSERT INTO products (name, price, quantity) VALUES (?, ?, ?)");
    query.addBindValue(product.name);
    query.addBindValue(product.price);
    query.addBindValue(product.quantity);
    if (!query.exec()) {
        qDebug() << "Add product failed:" << query.lastError().text();
        return false;
    }

    backupDatabaseToOneDrive(); // Backup after change
    return true;
}

bool DatabaseManager::updateProduct(const Product &product)
{
    QSqlQuery query;
    query.prepare("UPDATE products SET name=?, price=?, quantity=? WHERE id=?");
    query.addBindValue(product.name);
    query.addBindValue(product.price);
    query.addBindValue(product.quantity);
    query.addBindValue(product.id);
    if (!query.exec()) {
        qDebug() << "Update product failed:" << query.lastError().text();
        return false;
    }

    backupDatabaseToOneDrive(); // Backup after change
    return true;
}

bool DatabaseManager::deleteProduct(int id)
{
    QSqlQuery query;
    query.prepare("DELETE FROM products WHERE id=?");
    query.addBindValue(id);
    if (!query.exec()) {
        qDebug() << "Delete product failed:" << query.lastError().text();
        return false;
    }

    backupDatabaseToOneDrive(); // Backup after change
    return true;
}

QList<Product> DatabaseManager::getAllProducts()
{
    QList<Product> products;
    QSqlQuery query("SELECT id, name, price, quantity FROM products");
    while (query.next()) {
        Product p;
        p.id = query.value(0).toInt();
        p.name = query.value(1).toString();
        p.price = query.value(2).toDouble();
        p.quantity = query.value(3).toInt();
        products.append(p);
    }
    return products;
}

void DatabaseManager::backupDatabaseToOneDrive()
{
    QString dbPath = QDir::currentPath() + "/inventory.db";
    QFileInfo dbFile(dbPath);

    if (!dbFile.exists()) {
        qDebug() << "No database found to backup.";
        return;
    }

    QString oneDriveBackupFolder = QDir::homePath() + "/OneDrive/InventoryPOSBackups/";
    QDir().mkpath(oneDriveBackupFolder);

    QString timestamp = QDateTime::currentDateTime().toString("yyyyMMdd_HHmmss");
    QString backupFileName = QString("inventory_%1.db").arg(timestamp);
    QString backupPath = oneDriveBackupFolder + backupFileName;

    if (QFile::copy(dbPath, backupPath)) {
        qDebug() << "Database backed up to OneDrive:" << backupPath;
    } else {
        qDebug() << "Failed to back up database to OneDrive";
    }
}

bool DatabaseManager::updateQuantity(int id, int newQuantity)
{
    QSqlQuery query;
    query.prepare("UPDATE products SET quantity = :quantity WHERE id = :id");
    query.bindValue(":quantity", newQuantity);
    query.bindValue(":id", id);
    if (!query.exec()) {
        qWarning() << "Failed to update quantity:" << query.lastError();
        return false;
    }
    return true;
}

*/