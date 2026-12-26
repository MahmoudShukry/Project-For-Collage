#include "MainWindow.h"

#include <QStackedWidget>
#include <QWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QGridLayout>
#include <QLabel>
#include <QPushButton>
#include <QLineEdit>
#include <QComboBox>
#include <QTextEdit>
#include <QTableWidget>
#include <QHeaderView>
#include <QMessageBox>
#include <QInputDialog>
#include <QFrame>
#include <QSpacerItem>
#include <QApplication>
#include <QDialog>
#include <QDialogButtonBox>
#include <QCheckBox>

static QPushButton *makeButton(const QString &text, const QString &style = "primary")
{
    auto *button = new QPushButton(text);
    button->setCursor(Qt::PointingHandCursor);
    button->setMinimumHeight(42);
    if (style == "primary")
        button->setStyleSheet("QPushButton{background:#2563EB;color:white;border:0;border-radius:9px;padding:9px 18px;font-weight:600;} QPushButton:hover{background:#1D4ED8;}");
    else if (style == "danger")
        button->setStyleSheet("QPushButton{background:#DC2626;color:white;border:0;border-radius:9px;padding:9px 18px;font-weight:600;} QPushButton:hover{background:#B91C1C;}");
    else
        button->setStyleSheet("QPushButton{background:#E8EEF8;color:#183153;border:1px solid #D5DEEC;border-radius:9px;padding:9px 18px;font-weight:600;} QPushButton:hover{background:#DCE7F7;}");
    return button;
}

static QLabel *heading(const QString &text, int size = 22)
{
    auto *label = new QLabel(text);
    label->setStyleSheet(QString("color:#14233B;font-size:%1px;font-weight:700;").arg(size));
    return label;
}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle("Batch Buddy | Community Skill Sharing");
    resize(1120, 740);
    setMinimumSize(900, 620);
    setStyleSheet(
        "QMainWindow{background:#F4F7FB;}"
        "QWidget{font-family:'Segoe UI';font-size:10pt;color:#243247;}"
        "QLineEdit,QComboBox,QTextEdit{background:white;border:1px solid #D8E0EC;border-radius:7px;padding:8px;}"
        "QLineEdit:focus,QComboBox:focus,QTextEdit:focus{border:1px solid #3B82F6;}"
        "QTableWidget{background:white;border:1px solid #E1E7F0;border-radius:8px;gridline-color:#EEF2F7;}"
        "QHeaderView::section{background:#EAF0F8;color:#243B5A;padding:8px;border:0;font-weight:700;}"
    );

    pages = new QStackedWidget(this);
    setCentralWidget(pages);

    homePage = buildHomePage();
    loginPage = buildLoginPage();
    registerPage = buildRegisterPage();
    dashboardPage = buildDashboardPage();
    adminPage = buildAdminPage();

    pages->addWidget(homePage);
    pages->addWidget(loginPage);
    pages->addWidget(registerPage);
    pages->addWidget(dashboardPage);
    pages->addWidget(adminPage);
    showPage(homePage);
}

void MainWindow::showPage(QWidget *page)
{
    pages->setCurrentWidget(page);
}

void MainWindow::showMessage(const QString &title, const QString &message)
{
    QMessageBox::information(this, title, message);
}

QWidget *MainWindow::buildHomePage()
{
    auto *page = new QWidget;
    auto *outer = new QVBoxLayout(page);
    outer->setContentsMargins(70, 45, 70, 45);
    outer->addStretch();

    auto *panel = new QFrame;
    panel->setMaximumWidth(760);
    panel->setStyleSheet("QFrame{background:white;border:1px solid #E3EAF3;border-radius:22px;}");
    auto *layout = new QVBoxLayout(panel);
    layout->setContentsMargins(55, 48, 55, 48);
    layout->setSpacing(18);

    auto *brand = heading("Batch Buddy", 36);
    brand->setAlignment(Qt::AlignCenter);
    brand->setStyleSheet("color:#1D4ED8;font-size:36px;font-weight:800;");
    auto *subtitle = new QLabel("COMMUNITY SKILL SHARING PLATFORM");
    subtitle->setAlignment(Qt::AlignCenter);
    subtitle->setStyleSheet("color:#718096;letter-spacing:2px;font-size:10px;font-weight:700;");
    auto *intro = new QLabel("Learn together. Share what you know. Help each other succeed.");
    intro->setAlignment(Qt::AlignCenter);
    intro->setWordWrap(true);
    intro->setStyleSheet("color:#526176;font-size:13px;padding:10px;");

    layout->addWidget(brand);
    layout->addWidget(subtitle);
    layout->addSpacing(12);
    layout->addWidget(intro);

    auto *login = makeButton("Open My Account");
    auto *volunteer = makeButton("Register as Volunteer", "secondary");
    auto *seeker = makeButton("I Need Help", "secondary");
    auto *admin = makeButton("Administrator", "secondary");

    layout->addWidget(login);
    layout->addWidget(volunteer);
    layout->addWidget(seeker);
    layout->addWidget(admin);

    connect(login, &QPushButton::clicked, this, [this] {
        loginCode->clear();
        showPage(loginPage);
    });
    connect(volunteer, &QPushButton::clicked, this, [this] {
        regRole->setCurrentIndex(1);
        updateRegistrationFields();
        showPage(registerPage);
    });
    connect(seeker, &QPushButton::clicked, this, [this] {
        regRole->setCurrentIndex(0);
        updateRegistrationFields();
        showPage(registerPage);
    });
    connect(admin, &QPushButton::clicked, this, [this] {
        bool ok = false;
        const QString password = QInputDialog::getText(this, "Administrator Login",
            "Enter admin password:", QLineEdit::Password, QString(), &ok);
        if (ok && password == "admin123") {
            refreshAdmin();
            showPage(adminPage);
        } else if (ok) {
            QMessageBox::warning(this, "Access denied", "Incorrect administrator password.");
        }
    });

    auto *center = new QHBoxLayout;
    center->addStretch();
    center->addWidget(panel);
    center->addStretch();
    outer->addLayout(center);
    outer->addStretch();

    auto *footer = new QLabel("Batch Buddy • Student-to-student learning community");
    footer->setAlignment(Qt::AlignCenter);
    footer->setStyleSheet("color:#8A97A9;font-size:9pt;");
    outer->addWidget(footer);
    return page;
}

QWidget *MainWindow::buildLoginPage()
{
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(100, 70, 100, 70);
    layout->addStretch();

    auto *card = new QFrame;
    card->setMaximumWidth(560);
    card->setStyleSheet("QFrame{background:white;border:1px solid #E1E8F1;border-radius:18px;}");
    auto *form = new QVBoxLayout(card);
    form->setContentsMargins(38, 35, 38, 35);
    form->addWidget(heading("Welcome back", 27));
    form->addWidget(new QLabel("Enter your account code to continue."));
    loginCode = new QLineEdit;
    loginCode->setPlaceholderText("Your user code");
    form->addWidget(loginCode);

    auto *actions = new QHBoxLayout;
    auto *back = makeButton("Back", "secondary");
    auto *continueButton = makeButton("Continue");
    actions->addWidget(back);
    actions->addWidget(continueButton);
    form->addLayout(actions);

    connect(back, &QPushButton::clicked, this, [this] { showPage(homePage); });
    connect(continueButton, &QPushButton::clicked, this, [this] {
        currentUser = data.findUser(loginCode->text().trimmed());
        if (!currentUser) {
            QMessageBox::warning(this, "Account not found", "No account matches this code.");
            return;
        }
        refreshDashboard();
        showPage(dashboardPage);
    });

    auto *center = new QHBoxLayout;
    center->addStretch();
    center->addWidget(card);
    center->addStretch();
    layout->addLayout(center);
    layout->addStretch();
    return page;
}

QWidget *MainWindow::buildRegisterPage()
{
    auto *page = new QWidget;
    auto *outer = new QVBoxLayout(page);
    outer->setContentsMargins(65, 35, 65, 35);

    auto *title = heading("Create your Batch Buddy account", 25);
    outer->addWidget(title);
    outer->addWidget(new QLabel("Tell us a little about yourself. You can update your skills later."));

    auto *card = new QFrame;
    card->setStyleSheet("QFrame{background:white;border:1px solid #E1E8F1;border-radius:14px;}");
    auto *form = new QFormLayout(card);
    form->setContentsMargins(28, 24, 28, 24);
    form->setSpacing(13);

    regCode = new QLineEdit; regCode->setPlaceholderText("Unique code, e.g. STU100");
    regName = new QLineEdit; regName->setPlaceholderText("Full name");
    regGender = new QComboBox; regGender->addItems({"Male", "Female"});
    regContact = new QLineEdit; regContact->setPlaceholderText("Email / WhatsApp / Telegram");
    regCollege = new QLineEdit; regCollege->setPlaceholderText("College or faculty");
    regLevel = new QLineEdit; regLevel->setPlaceholderText("e.g. 1");
    regRole = new QComboBox; regRole->addItems({"Help Seeker", "Volunteer"});
    regVolunteerType = new QComboBox; regVolunteerType->addItems({"Student", "Teaching Assistant"});
    regSkills = new QLineEdit; regSkills->setPlaceholderText("Comma-separated skills, e.g. C++, Math, Physics");

    form->addRow("Account code", regCode);
    form->addRow("Full name", regName);
    form->addRow("Gender", regGender);
    form->addRow("Contact", regContact);
    form->addRow("College", regCollege);
    form->addRow("Level", regLevel);
    form->addRow("Account type", regRole);
    form->addRow("Volunteer type", regVolunteerType);
    form->addRow("Skills (volunteers)", regSkills);
    outer->addWidget(card);

    auto *buttons = new QHBoxLayout;
    auto *back = makeButton("Back", "secondary");
    auto *create = makeButton("Create Account");
    buttons->addWidget(back);
    buttons->addStretch();
    buttons->addWidget(create);
    outer->addLayout(buttons);

    connect(back, &QPushButton::clicked, this, [this] { showPage(homePage); });
    connect(regRole, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, [this] { updateRegistrationFields(); });
    connect(create, &QPushButton::clicked, this, [this] {
        QString error;
        const bool volunteer = regRole->currentIndex() == 1;
        if (data.registerUser(regCode->text(), regName->text(), regGender->currentText(),
                              regContact->text(), regCollege->text(), regLevel->text(),
                              volunteer, regVolunteerType->currentText(), regSkills->text(), error)) {
            currentUser = data.findUser(regCode->text().trimmed());
            showMessage("Account created", "Your account has been created successfully.");
            refreshDashboard();
            showPage(dashboardPage);
        } else {
            QMessageBox::warning(this, "Could not register", error);
        }
    });
    updateRegistrationFields();
    return page;
}

void MainWindow::updateRegistrationFields()
{
    const bool volunteer = regRole && regRole->currentIndex() == 1;
    if (regVolunteerType) regVolunteerType->setEnabled(volunteer);
    if (regSkills) regSkills->setEnabled(volunteer);
}

QWidget *MainWindow::buildDashboardPage()
{
    auto *page = new QWidget;
    auto *outer = new QVBoxLayout(page);
    outer->setContentsMargins(35, 28, 35, 28);
    auto *top = new QHBoxLayout;
    auto *titleBox = new QVBoxLayout;
    dashboardWelcome = heading("My Dashboard", 26);
    dashboardInfo = new QLabel;
    dashboardInfo->setStyleSheet("color:#6B7789;");
    titleBox->addWidget(dashboardWelcome);
    titleBox->addWidget(dashboardInfo);
    auto *logout = makeButton("Log out", "secondary");
    top->addLayout(titleBox);
    top->addStretch();
    top->addWidget(logout);
    outer->addLayout(top);
    connect(logout, &QPushButton::clicked, this, [this] {
        currentUser = nullptr;
        showPage(homePage);
    });

    auto *actions = new QHBoxLayout;
    auto *newRequest = makeButton("Create Help Request");
    auto *review = makeButton("Find Matching Requests", "secondary");
    auto *toggle = makeButton("Toggle Availability", "secondary");
    auto *addSkillButton = makeButton("Add Skill", "secondary");
    auto *complete = makeButton("Mark Selected Completed", "secondary");
    auto *rate = makeButton("Rate Selected", "secondary");
    auto *deleteAccount = makeButton("Delete Account", "danger");
    actions->addWidget(newRequest);
    actions->addWidget(review);
    actions->addWidget(toggle);
    actions->addWidget(addSkillButton);
    outer->addLayout(actions);

    auto *actions2 = new QHBoxLayout;
    actions2->addWidget(complete);
    actions2->addWidget(rate);
    actions2->addStretch();
    actions2->addWidget(deleteAccount);
    outer->addLayout(actions2);

    requestTable = new QTableWidget;
    requestTable->setColumnCount(6);
    requestTable->setHorizontalHeaderLabels({"Request ID", "Student", "Problem", "Status", "Volunteer", "Rating"});
    requestTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    requestTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    requestTable->setSelectionMode(QAbstractItemView::SingleSelection);
    requestTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    outer->addWidget(heading("Your requests", 17));
    outer->addWidget(requestTable);

    connect(newRequest, &QPushButton::clicked, this, [this] { createNewRequest(); });
    connect(review, &QPushButton::clicked, this, [this] {
        if (!currentUser || !currentUser->isVolunteer) {
            showMessage("Volunteer feature", "Register as a volunteer to review matching requests.");
            return;
        }
        const auto matches = data.matchingPendingRequests(currentUser->code);
        if (matches.isEmpty()) {
            showMessage("No matches", "There are no pending requests matching your skills right now.");
            return;
        }
        QStringList options;
        for (auto *r : matches)
            options << r->reqCode + " — " + r->problem + " (from " + r->seekerName + ")";
        bool ok = false;
        const QString chosen = QInputDialog::getItem(this, "Matching requests",
            "Choose a request to accept:", options, 0, false, &ok);
        if (!ok) return;
        const int index = options.indexOf(chosen);
        if (index >= 0) {
            QString error;
            if (data.acceptRequest(matches[index]->reqCode, currentUser->code, error))
                showMessage("Request accepted", "You accepted " + matches[index]->reqCode + ".");
            else
                QMessageBox::warning(this, "Could not accept", error);
            refreshDashboard();
        }
    });
    connect(toggle, &QPushButton::clicked, this, [this] {
        if (!currentUser || !currentUser->isVolunteer) {
            showMessage("Volunteer feature", "Only volunteers can change availability.");
            return;
        }
        data.toggleAvailability(currentUser->code);
        refreshDashboard();
    });
    connect(addSkillButton, &QPushButton::clicked, this, [this] {
        if (!currentUser || !currentUser->isVolunteer) {
            showMessage("Volunteer feature", "Only volunteers can add skills.");
            return;
        }
        bool ok = false;
        const QString skill = QInputDialog::getText(this, "Add skill", "Skill name:", QLineEdit::Normal, {}, &ok);
        if (!ok || skill.trimmed().isEmpty()) return;
        data.addSkill(currentUser->code, skill, {});
        refreshDashboard();
    });
    connect(complete, &QPushButton::clicked, this, [this] { completeSelectedRequest(); });
    connect(rate, &QPushButton::clicked, this, [this] { rateSelectedRequest(); });
    connect(deleteAccount, &QPushButton::clicked, this, [this] {
        if (!currentUser) return;
        if (QMessageBox::question(this, "Delete account",
            "Are you sure you want to permanently delete this account?") == QMessageBox::Yes) {
            data.deleteAccount(currentUser->code);
            currentUser = nullptr;
            showPage(homePage);
        }
    });

    return page;
}

void MainWindow::refreshDashboard()
{
    if (!currentUser) return;
    dashboardWelcome->setText("Hello, " + currentUser->name);
    QString details = currentUser->isVolunteer
        ? QString("Volunteer • %1 • Availability: %2 • Helped: %3")
              .arg(currentUser->volunteerType)
              .arg(currentUser->requestsClosed ? "Closed" : "Open")
              .arg(currentUser->helpedCount)
        : "Help seeker account";
    dashboardInfo->setText(details);

    const auto requests = data.requestsForUser(currentUser->code, false);
    const auto volunteerRequests = data.requestsForUser(currentUser->code, true);
    QVector<HelpRequest*> combined = requests;
    for (auto *r : volunteerRequests)
        if (!combined.contains(r)) combined.push_back(r);

    requestTable->setRowCount(combined.size());
    for (int row = 0; row < combined.size(); ++row) {
        HelpRequest *r = combined[row];
        const QString status = r->completed ? "Completed" : (r->accepted ? "Accepted" : "Pending");
        const QString other = r->seekerCode == currentUser->code ? r->seekerName : r->volunteerName;
        const int rating = r->seekerCode == currentUser->code ? r->seekerRating : r->volunteerRating;
        const QString ratingText = rating ? QString::number(rating) + "/5" : "—";
        const QString values[] = {r->reqCode, other, r->problem, status,
                                  r->volunteerName.isEmpty() ? "—" : r->volunteerName, ratingText};
        for (int col = 0; col < 6; ++col)
            requestTable->setItem(row, col, new QTableWidgetItem(values[col]));
    }
}

void MainWindow::createNewRequest()
{
    if (!currentUser) return;
    bool ok = false;
    const QString problem = QInputDialog::getText(this, "New help request",
        "What subject or topic do you need help with?", QLineEdit::Normal, {}, &ok);
    if (!ok) return;
    QString error;
    HelpRequest *request = data.createRequest(currentUser->code, problem, "Any", error);
    if (!request) QMessageBox::warning(this, "Could not create request", error);
    else showMessage("Request created", "Your request ID is " + request->reqCode + ".");
    refreshDashboard();
}

void MainWindow::acceptSelectedRequest()
{
    // Matching requests are accepted from the dedicated matching dialog.
}

void MainWindow::completeSelectedRequest()
{
    if (!currentUser) return;
    const int row = requestTable->currentRow();
    if (row < 0) {
        showMessage("Select a request", "Select one of your requests in the table first.");
        return;
    }
    const QString requestCode = requestTable->item(row, 0)->text();
    QString error;
    if (data.completeRequest(requestCode, currentUser->code, error))
        showMessage("Completed", "The request has been marked as completed.");
    else
        QMessageBox::warning(this, "Could not complete", error);
    refreshDashboard();
}

void MainWindow::rateSelectedRequest()
{
    if (!currentUser) return;
    const int row = requestTable->currentRow();
    if (row < 0) {
        showMessage("Select a request", "Select a completed request first.");
        return;
    }
    const QString requestCode = requestTable->item(row, 0)->text();
    bool asSeeker = false;
    for (HelpRequest *r : data.requestsForUser(currentUser->code, false))
        if (r->reqCode == requestCode) asSeeker = true;

    bool ok = false;
    const int rating = QInputDialog::getInt(this, "Rate experience",
        "Rating (1 to 5):", 5, 1, 5, 1, &ok);
    if (!ok) return;
    const QString feedback = QInputDialog::getText(this, "Feedback",
        "Write a short feedback:", QLineEdit::Normal, {}, &ok);
    if (!ok) return;
    QString error;
    if (data.rateRequest(requestCode, currentUser->code, asSeeker, rating, feedback, error))
        showMessage("Thank you", "Your rating has been saved.");
    else
        QMessageBox::warning(this, "Could not rate", error);
    refreshDashboard();
}

QWidget *MainWindow::buildAdminPage()
{
    auto *page = new QWidget;
    auto *outer = new QVBoxLayout(page);
    outer->setContentsMargins(30, 25, 30, 25);
    auto *top = new QHBoxLayout;
    top->addWidget(heading("Administrator Dashboard", 25));
    top->addStretch();
    auto *back = makeButton("Back to Home", "secondary");
    top->addWidget(back);
    outer->addLayout(top);
    connect(back, &QPushButton::clicked, this, [this] { showPage(homePage); });

    auto *stats = new QLabel;
    stats->setObjectName("adminStats");
    stats->setStyleSheet("background:#E8F0FE;color:#1E40AF;border-radius:9px;padding:14px;font-weight:700;");
    outer->addWidget(stats);

    outer->addWidget(heading("Users", 17));
    adminUsersTable = new QTableWidget;
    adminUsersTable->setColumnCount(6);
    adminUsersTable->setHorizontalHeaderLabels({"Code", "Name", "Role", "Contact", "College", "Helped"});
    adminUsersTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    adminUsersTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    adminUsersTable->setSelectionMode(QAbstractItemView::SingleSelection);
    adminUsersTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    outer->addWidget(adminUsersTable);

    auto *accountActions = new QHBoxLayout;
    auto *edit = makeButton("Edit selected account");
    auto *remove = makeButton("Delete selected account", "danger");
    accountActions->addWidget(edit);
    accountActions->addWidget(remove);
    accountActions->addStretch();
    outer->addLayout(accountActions);
    connect(edit, &QPushButton::clicked, this, [this] {
        const int row = adminUsersTable->currentRow();
        if (row < 0 || !adminUsersTable->item(row, 0)) {
            showMessage("Select account", "Select an account first.");
            return;
        }
        const QString code = adminUsersTable->item(row, 0)->text();
        User *u = data.findUser(code);
        if (!u) return;
        QDialog dialog(this);
        dialog.setWindowTitle("Edit account");
        auto *layout = new QVBoxLayout(&dialog);
        auto *form = new QFormLayout;
        layout->addLayout(form);
        auto *codeEdit = new QLineEdit(u->code);
        auto *name = new QLineEdit(u->name);
        auto *gender = new QComboBox;
        gender->addItems({"Male", "Female"});
        gender->setCurrentText(u->gender);
        auto *contact = new QLineEdit(u->contact);
        auto *college = new QLineEdit(u->college);
        auto *level = new QLineEdit(u->level);
        auto *role = new QCheckBox("Volunteer");
        role->setChecked(u->isVolunteer);
        auto *type = new QComboBox;
        type->addItems({"Student", "Teaching Assistant"});
        type->setCurrentText(u->volunteerType);
        auto *closed = new QCheckBox("Close availability");
        closed->setChecked(u->requestsClosed);
        QStringList skillList;
        for (Skill *s = u->skills; s; s = s->next) skillList << s->name;
        auto *skills = new QLineEdit(skillList.join(", "));
        form->addRow("Code", codeEdit);
        form->addRow("Name", name);
        form->addRow("Gender", gender);
        form->addRow("Contact", contact);
        form->addRow("College", college);
        form->addRow("Level", level);
        form->addRow("Role", role);
        form->addRow("Volunteer type", type);
        form->addRow("Availability", closed);
        form->addRow("Skills", skills);
        auto *buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel);
        layout->addWidget(buttons);
        connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
        connect(buttons, &QDialogButtonBox::accepted, &dialog, [&] {
            User values;
            values.code = codeEdit->text();
            values.name = name->text();
            values.gender = gender->currentText();
            values.contact = contact->text();
            values.college = college->text();
            values.level = level->text();
            values.isVolunteer = role->isChecked();
            values.volunteerType = type->currentText();
            values.requestsClosed = closed->isChecked();
            QString error;
            if (data.updateAccount(code, values, skills->text(), error)) dialog.accept();
            else QMessageBox::warning(&dialog, "Could not save", error);
        });
        dialog.exec();
        refreshAdmin();
    });
    connect(remove, &QPushButton::clicked, this, [this] {
        const int row = adminUsersTable->currentRow();
        if (row < 0 || !adminUsersTable->item(row, 0)) {
            showMessage("Select account", "Select an account first.");
            return;
        }
        const QString code = adminUsersTable->item(row, 0)->text();
        if (QMessageBox::question(this, "Delete account",
            "Delete this account and its related requests?") == QMessageBox::Yes) {
            data.deleteAccount(code);
            refreshAdmin();
        }
    });

    outer->addWidget(heading("All requests", 17));
    adminRequestsTable = new QTableWidget;
    adminRequestsTable->setColumnCount(5);
    adminRequestsTable->setHorizontalHeaderLabels({"ID", "Student", "Problem", "Volunteer", "Status"});
    adminRequestsTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    outer->addWidget(adminRequestsTable);
    return page;
}

void MainWindow::refreshAdmin()
{
    auto *stats = adminPage->findChild<QLabel*>("adminStats");
    if (stats)
        stats->setText(QString("Help seekers: %1     Volunteers: %2     Requests: %3     Pending: %4")
            .arg(data.seekerCount()).arg(data.volunteerCount())
            .arg(data.allRequests().size()).arg(data.pendingCount()));

    const auto users = data.allUsers();
    adminUsersTable->setRowCount(users.size());
    for (int row = 0; row < users.size(); ++row) {
        User *u = users[row];
        const QString values[] = {u->code, u->name, u->isVolunteer ? "Volunteer" : "Seeker",
                                  u->contact, u->college, QString::number(u->helpedCount)};
        for (int col = 0; col < 6; ++col)
            adminUsersTable->setItem(row, col, new QTableWidgetItem(values[col]));
    }

    const auto requests = data.allRequests();
    adminRequestsTable->setRowCount(requests.size());
    for (int row = 0; row < requests.size(); ++row) {
        HelpRequest *r = requests[row];
        const QString values[] = {r->reqCode, r->seekerName, r->problem, r->volunteerName,
            r->completed ? "Completed" : (r->accepted ? "Accepted" : "Pending")};
        for (int col = 0; col < 5; ++col)
            adminRequestsTable->setItem(row, col, new QTableWidgetItem(values[col]));
    }
}
