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
#include <QSpinBox>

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
            padding: 20px 24px;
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
    mainStackedWidget = new QStackedWidget;
    accountPage = createAccountPage();
    mainStackedWidget->addWidget(accountPage);
    mainStackedWidget->addWidget(createSalePage());
    mainStackedWidget->addWidget(createProductionPage());
    mainStackedWidget->addWidget(createInventoryPage());

    contentLayout->addLayout(sidebarLayout);
    contentLayout->addWidget(mainStackedWidget, 1);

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
    connect(productionButton, &QPushButton::clicked, [=](){ resetProductionPage(); onSidebarButtonClicked("Production"); });
    connect(inventoryButton, &QPushButton::clicked, [=](){ resetInventoryPage(); onSidebarButtonClicked("Inventory"); });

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
    // Remove any / don't call setStyleSheet here — keep global stylesheet in ctor.

    // Root widget for the production page
    productionPage = new QWidget;
    QVBoxLayout *productionAppLayout = new QVBoxLayout(productionPage);
    productionAppLayout->setContentsMargins(0, 0, 0, 0);
    productionAppLayout->setSpacing(0);

    // --- Production content (sidebar + content area) ---
    QWidget *productionContentWidget = new QWidget(productionPage);
    QHBoxLayout *productionContentLayout = new QHBoxLayout(productionContentWidget);
    productionContentLayout->setContentsMargins(0, 0, 0, 0);
    productionContentLayout->setSpacing(0);

    // --- Sidebar (use a widget so sizing is reliable) ---
    QWidget *productionSidebar = new QWidget(productionContentWidget);
    productionSidebar->setFixedWidth(220); // tweak width to match main sidebar
    productionSidebar->setStyleSheet("background-color: #2e2f31;"); // same-ish background

    QVBoxLayout *productionSidebarLayout = new QVBoxLayout(productionSidebar);
    productionSidebarLayout->setContentsMargins(0, 0, 0, 0);
    productionSidebarLayout->setSpacing(4);

    // Buttons: match main sidebar style & sizing
    preSliceButton = new QPushButton("Pre-Slice", productionSidebar);
    coldProteinButton = new QPushButton("Cold Protein", productionSidebar);

    QList<QPushButton*> prodButtons = { preSliceButton, coldProteinButton };
    for (QPushButton *btn : prodButtons) {
        btn->setMinimumHeight(64); // tall buttons
        btn->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        btn->setStyleSheet(R"(
            QPushButton {
                background-color: #61fb9cff;
                color: #000;
                font-weight: bold;
            }
            QPushButton:hover {
                background-color: #3fb779ff;
            }
        )");
        productionSidebarLayout->addWidget(btn);
    }
    productionSidebarLayout->addStretch();

    // --- Production stacked area (right side) ---
    productionStackedWidget = new QStackedWidget(productionContentWidget);
    QWidget *prodHome = new QWidget;
    QVBoxLayout *homeLayout = new QVBoxLayout(prodHome);
    homeLayout->addWidget(new QLabel("Production Home — select an operation"));
    homeLayout->addStretch();

    QWidget *prodPreSlice = new QWidget;
    QVBoxLayout *psLayout = new QVBoxLayout(prodPreSlice);
    psLayout->addWidget(new QLabel("Pre-Slice screen"));
    psLayout->addStretch();

    QWidget *prodColdProtein = new QWidget;
    QVBoxLayout *cpLayout = new QVBoxLayout(prodColdProtein);
    cpLayout->addWidget(new QLabel("Cold Protein screen"));
    cpLayout->addStretch();

    productionStackedWidget->addWidget(prodHome);         // index 0
    productionStackedWidget->addWidget(prodPreSlice);    // index 1
    productionStackedWidget->addWidget(prodColdProtein); // index 2

    // Default: show home
    productionStackedWidget->setCurrentIndex(0);

    // Add sidebar widget and stacked content to the content layout
    productionContentLayout->addWidget(productionSidebar);
    productionContentLayout->addWidget(productionStackedWidget, 1);

    // Wire up sidebar buttons to switch the productionStackedWidget
    connect(preSliceButton, &QPushButton::clicked, this, [=](){
        productionStackedWidget->setCurrentIndex(1);
    });
    connect(coldProteinButton, &QPushButton::clicked, this, [=](){
        productionStackedWidget->setCurrentIndex(2);
    });

    // Add the content widget to the top-level production layout
    productionAppLayout->addWidget(productionContentWidget);

    return productionPage;
}

/*
table->setStyleSheet(R"(
        QTableWidget {
            background-color: #282c34;
            gridline-color: #444;
            border: 1px solid #61dafb;
        }
        QHeaderView::section {
            background-color: #61dafb;
            color: black;
            font-weight: bold;
            padding: 6px;
            border: none;
        }
        QTableWidget::item {
            padding: 6px;
        }
        QTableWidget::item:selected {
            background-color: #52c7ea;
            color: black;
        }
    )");
*/





QWidget *MainWindow::createInventoryPage()
{
    /*
    QWidget *page = new QWidget;
    QVBoxLayout *mainLayout = new QVBoxLayout(page);

    QLabel *title = new QLabel("Inventory");
    title->setStyleSheet("font-size: 22px; font-weight: bold;");
    mainLayout->addWidget(title);

    QStackedWidget *inventoryStack = new QStackedWidget;
    mainLayout->addWidget(inventoryStack, 1);
    */

    inventoryPage = new QWidget;  // Store pointer for resets
    QVBoxLayout *mainLayout = new QVBoxLayout(inventoryPage);

    QLabel *title = new QLabel("Inventory");
    title->setStyleSheet("font-size: 22px; font-weight: bold;");
    mainLayout->addWidget(title);

    inventoryStack = new QStackedWidget(inventoryPage);
    inventoryStack->setObjectName("inventoryStack"); // So findChild can still find it if needed
    mainLayout->addWidget(inventoryStack, 1);

    // -------------------------------
    // INVENTORY LIST PAGE
    // -------------------------------
    QWidget *inventoryListPage = new QWidget;
    QVBoxLayout *listLayout = new QVBoxLayout(inventoryListPage);

    QTableWidget *table = new QTableWidget;
    table->setColumnCount(4);
    table->setHorizontalHeaderLabels({"ID", "Name", "Price", "Quantity"});
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setStyleSheet(R"(
        QTableWidget {
            background-color: #282c34;
            gridline-color: #444;
            border: 1px solid #61dafb;
        }
        QHeaderView::section {
            background-color: #61dafb;
            color: black;
            font-weight: bold;
            padding: 6px;
            border: none;
        }
        QTableWidget::item {
            padding: 6px;
        }
        QTableWidget::item:selected {
            background-color: #52c7ea;
            color: black;
        }
    )");
    listLayout->addWidget(table, 1);

    auto loadProducts = [=]() {
        table->setRowCount(0);
        QList<Product> products = dbManager->getAllProducts();
        table->setRowCount(products.size());
        for (int i = 0; i < products.size(); ++i) {
            const Product &p = products[i];
            table->setItem(i, 0, new QTableWidgetItem(QString::number(p.id)));
            table->setItem(i, 1, new QTableWidgetItem(p.name));
            table->setItem(i, 2, new QTableWidgetItem(QString::number(p.price, 'f', 2)));
            table->setItem(i, 3, new QTableWidgetItem(QString::number(p.quantity)));
        }
    };

    loadProducts();

    QHBoxLayout *buttonLayout = new QHBoxLayout;
    QPushButton *addBtn = new QPushButton("Add Item");
    QPushButton *removeBtn = new QPushButton("Remove Item");
    QPushButton *editBtn = new QPushButton("Edit Item");
    buttonLayout->addWidget(addBtn);
    buttonLayout->addWidget(removeBtn);
    buttonLayout->addWidget(editBtn);
    buttonLayout->addStretch();
    listLayout->addLayout(buttonLayout);

    inventoryStack->addWidget(inventoryListPage);

    // -------------------------------
    // ADD INVENTORY PAGE (tablet-friendly)
    // -------------------------------
    QWidget *addInventoryPage = new QWidget;
    QVBoxLayout *addLayout = new QVBoxLayout(addInventoryPage);

    QLabel *addTitle = new QLabel("Add to Inventory");
    addTitle->setStyleSheet("font-size: 24px; font-weight: bold;");
    addLayout->addWidget(addTitle, 0, Qt::AlignCenter);

    // Grid of product items
    QWidget *gridContainer = new QWidget;
    QGridLayout *gridLayout = new QGridLayout(gridContainer);
    gridLayout->setSpacing(30);
    gridLayout->setContentsMargins(20, 20, 20, 20);

    QStringList productNames = {"Cheese", "Tomatoes", "Lettuce", "Bread", "Sauce"};
    auto quantityMap = std::make_shared<QMap<QString, int>>();
    auto quantityLabels = std::make_shared<QMap<QString, QLabel*>>();


    int columns = 3; // 3 items per row
    for (int i = 0; i < productNames.size(); ++i) {
        QString name = productNames[i];

        QWidget *itemWidget = new QWidget;
        QVBoxLayout *itemLayout = new QVBoxLayout(itemWidget);
        itemLayout->setSpacing(10);
        itemLayout->setAlignment(Qt::AlignCenter);

        // Large item button
        QPushButton *itemButton = new QPushButton(name);
        itemButton->setFixedSize(220, 120);
        itemButton->setStyleSheet(R"(
            QPushButton {
                background-color: #61dafb;
                color: black;
                font-size: 22px;
                font-weight: bold;
                border-radius: 12px;
            }
            QPushButton:hover { background-color: #52c7ea; }
        )");

        // Quantity controls
        QWidget *qtyRow = new QWidget;
        QHBoxLayout *qtyLayout = new QHBoxLayout(qtyRow);
        qtyLayout->setContentsMargins(0, 0, 0, 0);
        qtyLayout->setSpacing(10);
        qtyLayout->setAlignment(Qt::AlignCenter);

        QPushButton *minusBtn = new QPushButton("-");
        minusBtn->setFixedSize(60, 60);
        minusBtn->setStyleSheet("font-size: 30px; font-weight: bold; background-color: #444; color: white; border-radius: 10px;");

        QLabel *qtyLabel = new QLabel("0");
        qtyLabel->setAlignment(Qt::AlignCenter);
        qtyLabel->setStyleSheet("font-size: 26px; min-width: 40px;");

        QPushButton *plusBtn = new QPushButton("+");
        plusBtn->setFixedSize(60, 60);
        plusBtn->setStyleSheet("font-size: 30px; font-weight: bold; background-color: #444; color: white; border-radius: 10px;");

        qtyLayout->addWidget(minusBtn);
        qtyLayout->addWidget(qtyLabel);
        qtyLayout->addWidget(plusBtn);

        itemLayout->addWidget(itemButton);
        itemLayout->addWidget(qtyRow);
        itemLayout->setAlignment(Qt::AlignCenter);

        gridLayout->addWidget(itemWidget, i / columns, i % columns);

        (*quantityMap)[name] = 0;
        (*quantityLabels)[name] = qtyLabel;

        connect(plusBtn, &QPushButton::clicked, [=]() {
            (*quantityMap)[name]++;
            qtyLabel->setText(QString::number((*quantityMap)[name]));
        });
        
        connect(minusBtn, &QPushButton::clicked, [=]() {
            if ((*quantityMap)[name] > 0)
                (*quantityMap)[name]--;
            qtyLabel->setText(QString::number((*quantityMap)[name]));
        });
    }

    addLayout->addWidget(gridContainer, 1, Qt::AlignCenter);

    // Confirm button
    QPushButton *confirmAddBtn = new QPushButton("Add Selected Items");
    confirmAddBtn->setFixedHeight(70);
    confirmAddBtn->setStyleSheet("font-size: 22px; font-weight: bold; background-color: #61dafb; color: black; border-radius: 12px;");
    addLayout->addSpacing(20);
    addLayout->addWidget(confirmAddBtn, 0, Qt::AlignCenter);

    inventoryStack->addWidget(addInventoryPage);

    // -------------------------------
    // CONNECTIONS
    // -------------------------------
    connect(addBtn, &QPushButton::clicked, [=]() {
        inventoryStack->setCurrentWidget(addInventoryPage);
    });

    connect(confirmAddBtn, &QPushButton::clicked, [=]() {
        bool anyAdded = false;
        for (const QString &name : productNames) {
            int qty = (*quantityMap)[name];
            if (qty > 0) {
                QList<Product> products = dbManager->getAllProducts();
                auto it = std::find_if(products.begin(), products.end(),
                                       [&](const Product &p) { return p.name == name; });

                if (it != products.end()) {
                    int newQty = it->quantity + qty;
                    dbManager->updateQuantity(it->id, newQty);
                } else {
                    Product newProduct;
                    newProduct.name = name;
                    newProduct.price = 0.0;
                    newProduct.quantity = qty;
                    dbManager->addProduct(newProduct);
                }

                anyAdded = true;
                (*quantityMap)[name] = 0;
                (*quantityLabels)[name]->setText("0");
            }
        }

        if (anyAdded) {
            loadProducts();
        }

        inventoryStack->setCurrentWidget(inventoryListPage);
    });

    connect(removeBtn, &QPushButton::clicked, [=]() {
        QList<QTableWidgetSelectionRange> selected = table->selectedRanges();
        if (selected.isEmpty()) {
            QMessageBox::warning(inventoryPage, "No Selection", "Please select an item to remove.");
            return;
        }

        int row = selected.first().topRow();
        int productId = table->item(row, 0)->text().toInt();
        QString productName = table->item(row, 1)->text();

        if (QMessageBox::question(inventoryPage, "Confirm Delete",
            QString("Delete '%1'?").arg(productName),
            QMessageBox::Yes | QMessageBox::No) == QMessageBox::Yes)
        {
            dbManager->deleteProduct(productId);
            loadProducts();
        }
    });

    mainLayout->addStretch();
    return inventoryPage;
    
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

    if (pageName == "Sale") mainStackedWidget->setCurrentIndex(1);
    else if (pageName == "Production") mainStackedWidget->setCurrentIndex(2);
    else if (pageName == "Inventory") mainStackedWidget->setCurrentIndex(3);
}

void MainWindow::showAccountPage()
{
    mainStackedWidget->setCurrentIndex(0);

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


void MainWindow::resetInventoryPage()
{
    if (!inventoryStack)
        return;

    inventoryStack->setCurrentIndex(0);
}


void MainWindow::resetProductionPage()
{
    if (!productionStackedWidget)
        return;

    productionStackedWidget->setCurrentIndex(0);
}

