#pragma once

#include <QMainWindow>
#include "DataManager.h"

class QStackedWidget;
class QWidget;
class QLineEdit;
class QComboBox;
class QTextEdit;
class QLabel;
class QTableWidget;
class QPushButton;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override = default;

private:
    DataManager data;
    User *currentUser = nullptr;
    QStackedWidget *pages = nullptr;
    QWidget *homePage = nullptr;
    QWidget *loginPage = nullptr;
    QWidget *registerPage = nullptr;
    QWidget *dashboardPage = nullptr;
    QWidget *adminPage = nullptr;

    QLineEdit *loginCode = nullptr;
    QLineEdit *regCode = nullptr;
    QLineEdit *regName = nullptr;
    QLineEdit *regContact = nullptr;
    QLineEdit *regCollege = nullptr;
    QLineEdit *regLevel = nullptr;
    QLineEdit *regSkills = nullptr;
    QComboBox *regGender = nullptr;
    QComboBox *regRole = nullptr;
    QComboBox *regVolunteerType = nullptr;

    QLabel *dashboardWelcome = nullptr;
    QLabel *dashboardInfo = nullptr;
    QTableWidget *requestTable = nullptr;
    QTableWidget *adminUsersTable = nullptr;
    QTableWidget *adminRequestsTable = nullptr;

    QWidget *buildHomePage();
    QWidget *buildLoginPage();
    QWidget *buildRegisterPage();
    QWidget *buildDashboardPage();
    QWidget *buildAdminPage();
    void showPage(QWidget *page);
    void refreshDashboard();
    void refreshAdmin();
    void showMessage(const QString &title, const QString &message);
    void createNewRequest();
    void acceptSelectedRequest();
    void completeSelectedRequest();
    void rateSelectedRequest();
    void updateRegistrationFields();
};
