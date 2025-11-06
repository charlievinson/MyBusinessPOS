#include "mainwindow.h"
#include "databasemanager.h"
#include "logindialog.h"
#include <QApplication>

#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QHeaderView>
#include <QMessageBox>
#include <QStackedWidget>
#include <QStackedLayout>

MainWindow::MainWindow(DatabaseManager *db, QWidget *parent)
    : QWidget(parent), dbManager(db)
{
    this->setWindowFlags(Qt::Window | Qt::FramelessWindowHint);

    // Global stylesheet (matches keypad theme)
    setStyleSheet(R"(
        QWidget {
            background-color: #20232a;
            color: #ffffff;
            font-family: 'Segoe UI', sans-serif;
            font-size: 16px;
        }
        QPushButton {
            background-color: #61dafb;
            border: none;
            border-radius: 8px;
            padding: 8px 16px;
            color: #000;
            font-weight: bold;
        }
        QPushButton:hover {
            background-color: #52c7ea;
        }
        QLabel {
            font-size: 18px;
        }
    )");

    // Main layout
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);

    // --- CONTENT AREA (branding + sidebar) ---
    QWidget *mainAppArea = new QWidget(this);
    QVBoxLayout *appLayout = new QVBoxLayout(mainAppArea);
    appLayout->setContentsMargins(0, 0, 0, 0);
    appLayout->setSpacing(0);

    // Branding bar (hidden initially)
    brandingBar = new QWidget(mainAppArea);
    brandingBar->setStyleSheet("background-color: #2C3E50;");
    brandingBar->setFixedHeight(60);

    QLabel *logoLabel = new QLabel(brandingBar);
    QPixmap logo(":/assets/logo.png");
    logoLabel->setPixmap(logo.scaled(40, 40, Qt::KeepAspectRatio, Qt::SmoothTransformation));

    QLabel *titleLabel = new QLabel("My Business POS", brandingBar);
    titleLabel->setStyleSheet("color: white; font-size: 20px; font-weight: bold;");

    QHBoxLayout *barLayout = new QHBoxLayout(brandingBar);
    barLayout->addWidget(logoLabel);
    barLayout->addWidget(titleLabel);
    barLayout->addStretch();

    // Main POS content (sidebar + stacked pages)
    contentWidget = new QWidget(mainAppArea);
    QHBoxLayout *contentLayout = new QHBoxLayout(contentWidget);

    // Sidebar
    QVBoxLayout *sidebarLayout = new QVBoxLayout;
    accountButton = new QPushButton("Account");
    saleButton = new QPushButton("Sale");
    productionButton = new QPushButton("Production");
    inventoryButton = new QPushButton("Inventory");

    sidebarLayout->addWidget(accountButton);
    sidebarLayout->addWidget(saleButton);
    sidebarLayout->addWidget(productionButton);
    sidebarLayout->addWidget(inventoryButton);
    sidebarLayout->addStretch();

    // Pages
    stackedWidget = new QStackedWidget;
    accountPage = createAccountPage();
    stackedWidget->addWidget(accountPage);
    stackedWidget->addWidget(createSalePage());
    stackedWidget->addWidget(createProductionPage());
    stackedWidget->addWidget(createInventoryPage());

    contentLayout->addLayout(sidebarLayout);
    contentLayout->addWidget(stackedWidget, 1);

    // Add branding + content to app area
    appLayout->addWidget(brandingBar);
    appLayout->addWidget(contentWidget);

    // --- LOGIN KEYPAD WIDGET ---
    loginWidget = new LoginDialog(dbManager, this);


    // --- STACK VIEW ---
    stackedView = new QStackedLayout;

    QWidget *loginContainer = new QWidget;
    QHBoxLayout *loginLayout = new QHBoxLayout(loginContainer);
    loginLayout->addStretch();
    loginLayout->addWidget(loginWidget);  // the smaller keypad
    loginLayout->addStretch();
    stackedView->addWidget(loginContainer);  // instead of loginWidget directly
    stackedView->addWidget(mainAppArea);  // index 1

    mainLayout->addLayout(stackedView);
    setLayout(mainLayout);

    this->showFullScreen();


    // Connections
    connect(loginWidget, &LoginDialog::loginSuccessful,
            this, &MainWindow::handleLoginSuccess);

    connect(accountButton, &QPushButton::clicked, this, &MainWindow::showAccountPage);
    connect(saleButton, &QPushButton::clicked, [=](){ onSidebarButtonClicked("Sale"); });
    connect(productionButton, &QPushButton::clicked, [=](){ onSidebarButtonClicked("Production"); });
    connect(inventoryButton, &QPushButton::clicked, [=](){ onSidebarButtonClicked("Inventory"); });

    // Default state
    currentUser.isLoggedIn = false;
    updateSidebarState();
    showAccountPage();
}

// --------------------------
// Pages
// --------------------------
QWidget *MainWindow::createAccountPage()
{
    QWidget *page = new QWidget;
    QVBoxLayout *layout = new QVBoxLayout(page);

    QLabel *title = new QLabel("Account");
    title->setStyleSheet("font-size: 22px; font-weight: bold;");
    layout->addWidget(title);

    layout->addStretch();
    return page;
}

QWidget *MainWindow::createSalePage()
{
    QWidget *page = new QWidget;
    QVBoxLayout *layout = new QVBoxLayout(page);
    layout->addWidget(new QLabel("Sale Screen — ready for transactions"));
    layout->addStretch();
    return page;
}

QWidget *MainWindow::createProductionPage()
{
    QWidget *page = new QWidget;
    QVBoxLayout *layout = new QVBoxLayout(page);
    layout->addWidget(new QLabel("Production Screen — manage batches or orders"));
    layout->addStretch();
    return page;
}

QWidget *MainWindow::createInventoryPage()
{
    QWidget *page = new QWidget;
    QVBoxLayout *layout = new QVBoxLayout(page);
    layout->addWidget(new QLabel("Inventory Screen — manage stock levels"));
    layout->addStretch();
    return page;
}

void MainWindow::handleLoginSuccess(const User &user)
{
    currentUser = user;
    currentUser.isLoggedIn = true;

    // Show main app area
    stackedView->setCurrentIndex(1);

    brandingBar->show();
    contentWidget->show();

    updateSidebarState();
    showAccountPage();
}

void MainWindow::handleLogout()
{
    currentUser = User();
    currentUser.isLoggedIn = false;

    // Go back to login screen
    stackedView->setCurrentIndex(0);

    brandingBar->hide();
    contentWidget->hide();

    updateSidebarState();
    showAccountPage();
}

void MainWindow::updateSidebarState()
{
    bool loggedIn = currentUser.isLoggedIn;
    saleButton->setEnabled(loggedIn);
    productionButton->setEnabled(loggedIn);
    inventoryButton->setEnabled(loggedIn);
}


// --------------------------
// Sidebar page switching
// --------------------------
void MainWindow::onSidebarButtonClicked(const QString &pageName)
{
    if (!currentUser.isLoggedIn) {
        QMessageBox::warning(this, "Access Denied", "Please log in first.");
        showAccountPage();
        return;
    }

    if (pageName == "Sale") stackedWidget->setCurrentIndex(1);
    else if (pageName == "Production") stackedWidget->setCurrentIndex(2);
    else if (pageName == "Inventory") stackedWidget->setCurrentIndex(3);
}

void MainWindow::showAccountPage()
{
    stackedWidget->setCurrentIndex(0);

    QVBoxLayout *layout = qobject_cast<QVBoxLayout*>(accountPage->layout());
    if (!layout) return;

    // Remove all widgets except title
    QLayoutItem *child;
    while ((child = layout->takeAt(1)) != nullptr) {
        delete child->widget();
        delete child;
    }

    if (currentUser.isLoggedIn) {
        QLabel *loggedInLabel = new QLabel("Logged in as: " + currentUser.name);
        QPushButton *logoutBtn = new QPushButton("Log Out");
        QPushButton *switchBtn = new QPushButton("Switch User");

        layout->addWidget(loggedInLabel);
        layout->addWidget(logoutBtn);
        layout->addWidget(switchBtn);

        connect(logoutBtn, &QPushButton::clicked, this, &MainWindow::handleLogout);
        connect(switchBtn, &QPushButton::clicked, this, &MainWindow::handleLogout);
    }

    layout->addStretch();
}
