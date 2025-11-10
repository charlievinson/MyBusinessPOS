#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QWidget>
#include <QPushButton>
#include <QStackedWidget>
#include "databasemanager.h"
#include "user.h"
class LoginDialog;
class QStackedLayout;

class MainWindow : public QWidget
{
    Q_OBJECT
signals:
    void inventoryUpdated();
public:
    explicit MainWindow(DatabaseManager *dbManager, QWidget *parent = nullptr);


private slots:
    void showAccountPage();
    void handleLogout();
    void handleLoginSuccess(const User &user);
    void onSidebarButtonClicked(const QString &pageName);


private:
    DatabaseManager *dbManager;
    QStackedWidget *mainStackedWidget;
    QStackedWidget *productionStackedWidget;
    QStackedWidget *inventoryStack;
    QWidget *createAccountPage();
    QWidget *createSalePage();
    QWidget *createProductionPage();
    QWidget *createInventoryPage();

    // Pages
    QWidget *accountPage;
    QWidget *salePage;
    QWidget *productionPage;
    QWidget *inventoryPage;

    QPushButton *accountButton;
    QPushButton *saleButton;
    QPushButton *productionButton;
    QPushButton *inventoryButton;
    QPushButton *preSliceButton;
    QPushButton *coldProteinButton;

    LoginDialog *loginWidget;     // keypad / login dialog
    QWidget *contentWidget;       // main content widget (sidebar + stacked pages)
    QWidget *productionContentWidget;
    QWidget *brandingBar;
    QStackedLayout *stackedView;  // switches between login view and mainAppArea
    User currentUser;
    void updateSidebarState();
    void resetProductionPage();
    void resetInventoryPage();
};

#endif // MAINWINDOW_H

