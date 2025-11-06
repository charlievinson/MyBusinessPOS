#ifndef LOGINDIALOG_H
#define LOGINDIALOG_H

#include <QWidget>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include <QGridLayout>
#include "databasemanager.h"

class LoginDialog : public QWidget
{
    Q_OBJECT

public:
    explicit LoginDialog(DatabaseManager *db, QWidget *parent = nullptr);

signals:
    void loginSuccessful(const User &user);

private slots:
    void handleButtonClicked();
    void handleClearClicked();
    void handleLoginClicked();

private:
    DatabaseManager *dbManager;
    QLineEdit *pinDisplay;
    QString enteredCode;

    void setupUI();
};

#endif // LOGINDIALOG_H
