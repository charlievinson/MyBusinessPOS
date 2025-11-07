#include "logindialog.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QMessageBox>

LoginDialog::LoginDialog(DatabaseManager *db, QWidget *parent)
    : QWidget(parent), dbManager(db)
{
    setupUI();
}

void LoginDialog::setupUI()
{

    setFixedWidth(300);

    // Background styling
    setStyleSheet(R"(
        QWidget {
            background-color: #20232a;
            color: white;
            font-family: 'Segoe UI', sans-serif;
        }
        QPushButton {
            background-color: #61dafb;
            color: black;
            font-size: 20px;
            font-weight: bold;
            border-radius: 10px;
            padding: 15px;
        }
        QPushButton:hover {
            background-color: #52c7ea;
        }
        QLineEdit {
            background-color: #333;
            color: white;
            border: 2px solid #61dafb;
            border-radius: 8px;
            font-size: 24px;
            padding: 10px;
            letter-spacing: 5px;
        }
    )");

    // Display for entered code
    pinDisplay = new QLineEdit;
    pinDisplay->setFixedWidth(250);
    pinDisplay->setEchoMode(QLineEdit::Password);
    pinDisplay->setAlignment(Qt::AlignCenter);
    pinDisplay->setReadOnly(true);

    // Keypad grid
    QGridLayout *keypadLayout = new QGridLayout;

    QStringList buttons = {
        "1", "2", "3",
        "4", "5", "6",
        "7", "8", "9",
        "Clear", "0", "Login"
    };

    int row = 0, col = 0;
    for (const QString &text : buttons)
    {
        QPushButton *btn = new QPushButton(text);
        keypadLayout->addWidget(btn, row, col);

        if (text == "Clear") {
            connect(btn, &QPushButton::clicked, this, &LoginDialog::handleClearClicked);
        } else if (text == "Login") {
            connect(btn, &QPushButton::clicked, this, &LoginDialog::handleLoginClicked);
        } else {
            connect(btn, &QPushButton::clicked, this, &LoginDialog::handleButtonClicked);
        }

        col++;
        if (col > 2) { col = 0; row++; }
    }

    // Center the keypad vertically
    QVBoxLayout *outerLayout = new QVBoxLayout(this);
    outerLayout->addStretch();
    outerLayout->addWidget(pinDisplay, 0, Qt::AlignCenter);
    outerLayout->addSpacing(20);
    outerLayout->addLayout(keypadLayout);
    outerLayout->addStretch();
    setLayout(outerLayout);
}

void LoginDialog::handleButtonClicked()
{
    QPushButton *button = qobject_cast<QPushButton*>(sender());

    if (button) {
        enteredCode += button->text();
        pinDisplay->setText(QString("*").repeated(enteredCode.length()));
    }
}

void LoginDialog::handleClearClicked()
{
    enteredCode.clear();
    pinDisplay->clear();
}

void LoginDialog::handleLoginClicked()
{
    if (enteredCode.isEmpty()) {
        QMessageBox emptyPinMsgBox(this);
        emptyPinMsgBox.setWindowFlags(Qt::Dialog | Qt::FramelessWindowHint);
        emptyPinMsgBox.setText("Please enter PIN");
        emptyPinMsgBox.exec();
        return;
    }

    User user = dbManager->getUserByPin(enteredCode);
    if (user.isValid()) {
        emit loginSuccessful(user);
        enteredCode.clear();
        pinDisplay->clear();
    } else {

        QMessageBox invalidPinMsgBox(this);
        invalidPinMsgBox.setWindowFlags(Qt::Dialog | Qt::FramelessWindowHint);
        invalidPinMsgBox.setText("Invalid PIN");
        invalidPinMsgBox.exec();

        enteredCode.clear();
        pinDisplay->clear();
    }
}
