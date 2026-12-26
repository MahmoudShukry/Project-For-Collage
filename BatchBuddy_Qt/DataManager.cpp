#include "DataManager.h"

#include <QFile>
#include <QTextStream>
#include <QDir>
#include <QDateTime>
#include <QStringList>

DataManager::DataManager()
{
    load();
}

DataManager::~DataManager()
{
    freeUsersRecursive(usersHead);
    freeRequestsRecursive(requestsHead);
    while (queueHead) {
        QueueNode *old = queueHead;
        queueHead = queueHead->next;
        delete old;
    }
    while (activityTop) {
        StackNode *old = activityTop;
        activityTop = activityTop->next;
        delete old;
    }
}

QString DataManager::clean(const QString &value) const
{
    QString result = value;
    result.replace('|', '/');
    result.replace('\n', ' ');
    result.replace('\r', ' ');
    return result.trimmed();
}

void DataManager::appendSkillRecursive(Skill *&head, Skill *node)
{
    if (!head) {
        head = node;
        return;
    }
    appendSkillRecursive(head->next, node);
}

void DataManager::freeSkillsRecursive(Skill *head)
{
    if (!head) return;
    freeSkillsRecursive(head->next);
    delete head;
}

void DataManager::freeUsersRecursive(User *head)
{
    if (!head) return;
    freeUsersRecursive(head->next);
    freeSkillsRecursive(head->skills);
    delete head;
}

void DataManager::freeRequestsRecursive(HelpRequest *head)
{
    if (!head) return;
    freeRequestsRecursive(head->next);
    delete head;
}

void DataManager::enqueue(HelpRequest *request)
{
    auto *node = new QueueNode(request);
    if (queueTail) queueTail->next = node;
    else queueHead = node;
    queueTail = node;
    ++queueCount;
}

HelpRequest *DataManager::dequeue()
{
    if (!queueHead) return nullptr;
    QueueNode *node = queueHead;
    HelpRequest *request = node->data;
    queueHead = node->next;
    if (!queueHead) queueTail = nullptr;
    delete node;
    --queueCount;
    return request;
}

void DataManager::pushActivity(const QString &message)
{
    activityTop = new StackNode(message, activityTop);
    ++activityCount;
}

User *DataManager::findUser(const QString &code) const
{
    for (User *u = usersHead; u; u = u->next)
        if (u->code == code) return u;
    return nullptr;
}

bool DataManager::skillMatchesRecursive(Skill *head, const QString &problemLower) const
{
    if (!head) return false;
    if (problemLower.contains(head->name.toLower())) return true;
    return skillMatchesRecursive(head->next, problemLower);
}

bool DataManager::registerUser(const QString &code, const QString &name, const QString &gender,
                               const QString &contact, const QString &college, const QString &level,
                               bool volunteer, const QString &volunteerType,
                               const QString &skillNames, QString &error)
{
    const QString safeCode = clean(code);
    if (safeCode.isEmpty() || clean(name).isEmpty()) {
        error = "Please enter at least a user code and full name.";
        return false;
    }
    if (findUser(safeCode)) {
        error = "This user code already exists. Please choose another one.";
        return false;
    }

    auto *u = new User;
    u->code = safeCode;
    u->name = clean(name);
    u->gender = clean(gender);
    u->contact = clean(contact);
    u->college = clean(college);
    u->level = clean(level);
    u->isSeeker = true;
    u->isVolunteer = volunteer;
    u->volunteerType = volunteer ? clean(volunteerType) : QString();

    if (volunteer) {
        const QStringList skills = skillNames.split(',', Qt::SkipEmptyParts);
        for (const QString &raw : skills) {
            const QString skill = clean(raw);
            if (!skill.isEmpty())
                appendSkillRecursive(u->skills, new Skill{skill, QString(), nullptr});
        }
    }

    if (!usersHead) usersHead = u;
    else {
        User *tail = usersHead;
        while (tail->next) tail = tail->next;
        tail->next = u;
    }

    pushActivity(u->name + " registered");
    save();
    return true;
}

HelpRequest *DataManager::createRequest(const QString &seekerCode, const QString &problem,
                                        const QString &preferredGender, QString &error)
{
    User *seeker = findUser(seekerCode);
    if (!seeker) {
        error = "User account was not found.";
        return nullptr;
    }
    if (clean(problem).isEmpty()) {
        error = "Please describe what you need help with.";
        return nullptr;
    }

    int number = 1;
    for (HelpRequest *r = requestsHead; r; r = r->next) {
        if (r->reqCode.startsWith("REQ"))
            number = qMax(number, r->reqCode.mid(3).toInt() + 1);
    }

    auto *r = new HelpRequest;
    r->reqCode = "REQ" + QString::number(number);
    r->seekerCode = seeker->code;
    r->seekerContact = seeker->contact;
    r->seekerName = seeker->name;
    r->college = seeker->college;
    r->level = seeker->level;
    r->problem = clean(problem);
    Q_UNUSED(preferredGender);
    r->preferredGender = "Any";

    if (!requestsHead) requestsHead = r;
    else {
        HelpRequest *tail = requestsHead;
        while (tail->next) tail = tail->next;
        tail->next = r;
    }
    enqueue(r);
    pushActivity(r->reqCode + " created by " + seeker->name);
    save();
    return r;
}

QVector<HelpRequest*> DataManager::requestsForUser(const QString &code, bool asVolunteer) const
{
    QVector<HelpRequest*> result;
    for (HelpRequest *r = requestsHead; r; r = r->next) {
        if (asVolunteer ? r->volunteerCode == code : r->seekerCode == code)
            result.push_back(r);
    }
    return result;
}

QVector<HelpRequest*> DataManager::matchingPendingRequests(const QString &volunteerCode) const
{
    QVector<HelpRequest*> result;
    User *v = findUser(volunteerCode);
    if (!v || !v->isVolunteer || v->requestsClosed) return result;

    for (HelpRequest *r = requestsHead; r; r = r->next) {
        if (r->accepted || r->completed || r->seekerCode == volunteerCode) continue;
        if (skillMatchesRecursive(v->skills, r->problem.toLower()))
            result.push_back(r);
    }
    return result;
}

bool DataManager::acceptRequest(const QString &requestCode, const QString &volunteerCode, QString &error)
{
    User *v = findUser(volunteerCode);
    if (!v || !v->isVolunteer || v->requestsClosed) {
        error = "Your volunteer availability is closed or your account is not a volunteer.";
        return false;
    }
    for (HelpRequest *r = requestsHead; r; r = r->next) {
        if (r->reqCode == requestCode && !r->accepted && !r->completed) {
            r->accepted = true;
            r->volunteerCode = v->code;
            r->volunteerName = v->name;
            pushActivity(r->reqCode + " accepted by " + v->name);
            save();
            return true;
        }
    }
    error = "This request is no longer available.";
    return false;
}

bool DataManager::completeRequest(const QString &requestCode, const QString &userCode, QString &error)
{
    for (HelpRequest *r = requestsHead; r; r = r->next) {
        if (r->reqCode == requestCode && r->accepted && !r->completed
            && (r->seekerCode == userCode || r->volunteerCode == userCode)) {
            r->completed = true;
            User *v = findUser(r->volunteerCode);
            if (v) ++v->helpedCount;
            pushActivity(r->reqCode + " completed");
            save();
            return true;
        }
    }
    error = "Request not found, not accepted, or not assigned to your account.";
    return false;
}

bool DataManager::rateRequest(const QString &requestCode, const QString &userCode, bool asSeeker,
                              int rating, const QString &feedback, QString &error)
{
    for (HelpRequest *r = requestsHead; r; r = r->next) {
        const bool owner = asSeeker ? r->seekerCode == userCode : r->volunteerCode == userCode;
        const int existing = asSeeker ? r->seekerRating : r->volunteerRating;
        if (r->reqCode == requestCode && owner && r->completed && existing == 0) {
            if (rating < 1 || rating > 5) {
                error = "Rating must be between 1 and 5.";
                return false;
            }
            if (asSeeker) {
                r->seekerRating = rating;
                r->seekerFeedback = clean(feedback);
            } else {
                r->volunteerRating = rating;
                r->volunteerFeedback = clean(feedback);
            }
            pushActivity(r->reqCode + " received a rating");
            save();
            return true;
        }
    }
    error = "No completed, unrated request was found for this account.";
    return false;
}

bool DataManager::toggleAvailability(const QString &code)
{
    User *u = findUser(code);
    if (!u || !u->isVolunteer) return false;
    u->requestsClosed = !u->requestsClosed;
    save();
    return true;
}

bool DataManager::addSkill(const QString &code, const QString &name, const QString &description)
{
    User *u = findUser(code);
    if (!u || !u->isVolunteer || clean(name).isEmpty()) return false;
    appendSkillRecursive(u->skills, new Skill{clean(name), clean(description), nullptr});
    save();
    return true;
}

bool DataManager::deleteAccount(QString code)
{
    User *previous = nullptr;
    User *current = usersHead;
    while (current) {
        if (current->code == code) {
            // Remove requests involving this account before freeing it.
            while (queueHead) dequeue();
            HelpRequest **link = &requestsHead;
            while (*link) {
                HelpRequest *r = *link;
                if (r->seekerCode == code || r->volunteerCode == code) {
                    *link = r->next;
                    delete r;
                } else {
                    link = &r->next;
                }
            }
            for (HelpRequest *r = requestsHead; r; r = r->next)
                if (!r->accepted && !r->completed) enqueue(r);
            if (previous) previous->next = current->next;
            else usersHead = current->next;
            freeSkillsRecursive(current->skills);
            delete current;
            pushActivity(code + " deleted account");
            save();
            return true;
        }
        previous = current;
        current = current->next;
    }
    return false;
}

bool DataManager::updateAccount(const QString &oldCode, const User &values,
                                const QString &skills, QString &error)
{
    User *u = findUser(oldCode);
    const QString code = clean(values.code);
    if (!u || code.isEmpty() || clean(values.name).isEmpty()) {
        error = "Account code and name are required.";
        return false;
    }
    if (code != oldCode && findUser(code)) {
        error = "This account code already exists.";
        return false;
    }
    u->code = code;
    u->name = clean(values.name);
    u->gender = clean(values.gender);
    u->contact = clean(values.contact);
    u->college = clean(values.college);
    u->level = clean(values.level);
    u->isVolunteer = values.isVolunteer;
    u->isSeeker = true;
    u->volunteerType = u->isVolunteer ? clean(values.volunteerType) : QString();
    u->requestsClosed = values.requestsClosed;
    freeSkillsRecursive(u->skills);
    u->skills = nullptr;
    if (u->isVolunteer) {
        for (const QString &part : skills.split(',', Qt::SkipEmptyParts)) {
            const QString name = clean(part);
            if (!name.isEmpty()) appendSkillRecursive(u->skills, new Skill{name, {}, nullptr});
        }
    }
    for (HelpRequest *r = requestsHead; r; r = r->next) {
        if (r->seekerCode == oldCode) {
            r->seekerCode = code;
            r->seekerName = u->name;
            r->seekerContact = u->contact;
            r->college = u->college;
            r->level = u->level;
        }
        if (r->volunteerCode == oldCode) {
            r->volunteerCode = code;
            r->volunteerName = u->name;
        }
        if (r->chosenVolunteer == oldCode) r->chosenVolunteer = code;
    }
    pushActivity(code + " account updated");
    save();
    return true;
}

QVector<User*> DataManager::allUsers() const
{
    QVector<User*> result;
    for (User *u = usersHead; u; u = u->next) result.push_back(u);
    return result;
}

QVector<HelpRequest*> DataManager::allRequests() const
{
    QVector<HelpRequest*> result;
    for (HelpRequest *r = requestsHead; r; r = r->next) result.push_back(r);
    return result;
}

QStringList DataManager::recentActivity() const
{
    QStringList result;
    for (StackNode *n = activityTop; n && result.size() < 10; n = n->next)
        result << n->data;
    return result;
}

int DataManager::seekerCount() const
{
    int count = 0;
    for (User *u = usersHead; u; u = u->next)
        if (u->isSeeker && !u->isVolunteer) ++count;
    return count;
}

int DataManager::volunteerCount() const
{
    int count = 0;
    for (User *u = usersHead; u; u = u->next)
        if (u->isVolunteer) ++count;
    return count;
}

int DataManager::pendingCount() const
{
    int count = 0;
    for (HelpRequest *r = requestsHead; r; r = r->next)
        if (!r->accepted && !r->completed) ++count;
    return count;
}

void DataManager::save() const
{
    QFile usersFile("users.txt");
    if (usersFile.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QTextStream out(&usersFile);
        for (User *u = usersHead; u; u = u->next) {
            QStringList skillNames;
            for (Skill *s = u->skills; s; s = s->next) skillNames << s->name;
            out << u->code << '|' << u->name << '|' << u->gender << '|' << u->contact << '|'
                << u->college << '|' << u->level << '|' << u->volunteerType << '|'
                << u->requestsClosed << '|' << u->isVolunteer << '|' << u->isSeeker << '|'
                << u->helpedCount << '|' << skillNames.join(',') << '\n';
        }
    }

    QFile requestsFile("requests.txt");
    if (requestsFile.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QTextStream out(&requestsFile);
        for (HelpRequest *r = requestsHead; r; r = r->next) {
            out << r->reqCode << '|' << r->seekerCode << '|' << r->seekerContact << '|'
                << r->seekerName << '|' << r->problem << '|' << r->preferredGender << '|'
                << r->college << '|' << r->level << '|' << r->chosenVolunteer << '|'
                << r->volunteerCode << '|' << r->volunteerName << '|' << r->accepted << '|'
                << r->completed << '|' << r->seekerRating << '|' << r->volunteerRating << '|'
                << r->seekerFeedback << '|' << r->volunteerFeedback << '\n';
        }
    }
}

void DataManager::load()
{
    QFile usersFile("users.txt");
    if (usersFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QTextStream in(&usersFile);
        while (!in.atEnd()) {
            const QString line = in.readLine();
            if (line.trimmed().isEmpty()) continue;
            const QStringList p = line.split('|', Qt::KeepEmptyParts);
            if (p.size() < 12) continue;
            auto *u = new User;
            u->code = p[0]; u->name = p[1]; u->gender = p[2]; u->contact = p[3];
            u->college = p[4]; u->level = p[5]; u->volunteerType = p[6];
            u->requestsClosed = p[7] == "1";
            u->isVolunteer = p[8] == "1";
            u->isSeeker = p[9] == "1";
            u->helpedCount = p[10].toInt();
            const QStringList skills = p[11].split(',', Qt::SkipEmptyParts);
            for (const QString &skill : skills)
                appendSkillRecursive(u->skills, new Skill{skill, QString(), nullptr});
            if (!usersHead) usersHead = u;
            else {
                User *tail = usersHead;
                while (tail->next) tail = tail->next;
                tail->next = u;
            }
        }
    }

    QFile requestsFile("requests.txt");
    if (requestsFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QTextStream in(&requestsFile);
        while (!in.atEnd()) {
            const QString line = in.readLine();
            if (line.trimmed().isEmpty()) continue;
            const QStringList p = line.split('|', Qt::KeepEmptyParts);
            if (p.size() < 17) continue;
            auto *r = new HelpRequest;
            r->reqCode = p[0]; r->seekerCode = p[1]; r->seekerContact = p[2];
            r->seekerName = p[3]; r->problem = p[4]; r->preferredGender = p[5];
            r->college = p[6]; r->level = p[7]; r->chosenVolunteer = p[8];
            r->volunteerCode = p[9]; r->volunteerName = p[10];
            r->accepted = p[11] == "1"; r->completed = p[12] == "1";
            // The original console version stored startTime at column 13.
            const int offset = (p.size() >= 18) ? 1 : 0;
            r->seekerRating = p[13 + offset].toInt();
            r->volunteerRating = p[14 + offset].toInt();
            r->seekerFeedback = p[15 + offset];
            r->volunteerFeedback = p[16 + offset];
            if (!requestsHead) requestsHead = r;
            else {
                HelpRequest *tail = requestsHead;
                while (tail->next) tail = tail->next;
                tail->next = r;
            }
            if (!r->accepted && !r->completed) enqueue(r);
        }
    }
}
