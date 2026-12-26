#pragma once

#include <QString>
#include <QVector>
#include <QStringList>

struct Skill {
    QString name;
    QString description;
    Skill *next = nullptr;
};

struct User {
    QString code, name, gender, contact, college, level, volunteerType;
    Skill *skills = nullptr;
    bool requestsClosed = false;
    bool isVolunteer = false;
    bool isSeeker = false;
    int helpedCount = 0;
    User *next = nullptr;
};

struct HelpRequest {
    QString reqCode, seekerCode, seekerContact, seekerName, problem, preferredGender;
    QString college, level, chosenVolunteer, volunteerCode, volunteerName;
    bool accepted = false;
    bool completed = false;
    int seekerRating = 0;
    int volunteerRating = 0;
    QString seekerFeedback, volunteerFeedback;
    HelpRequest *next = nullptr;
};

class DataManager
{
public:
    DataManager();
    ~DataManager();

    User *findUser(const QString &code) const;
    bool registerUser(const QString &code, const QString &name, const QString &gender,
                      const QString &contact, const QString &college, const QString &level,
                      bool volunteer, const QString &volunteerType,
                      const QString &skillNames, QString &error);
    HelpRequest *createRequest(const QString &seekerCode, const QString &problem,
                               const QString &preferredGender, QString &error);
    QVector<HelpRequest*> requestsForUser(const QString &code, bool asVolunteer) const;
    QVector<HelpRequest*> matchingPendingRequests(const QString &volunteerCode) const;
    bool acceptRequest(const QString &requestCode, const QString &volunteerCode, QString &error);
    bool completeRequest(const QString &requestCode, const QString &userCode, QString &error);
    bool rateRequest(const QString &requestCode, const QString &userCode, bool asSeeker,
                     int rating, const QString &feedback, QString &error);
    bool toggleAvailability(const QString &code);
    bool addSkill(const QString &code, const QString &name, const QString &description);
    bool deleteAccount(QString code);
    bool updateAccount(const QString &oldCode, const User &values,
                       const QString &skills, QString &error);
    QVector<User*> allUsers() const;
    QVector<HelpRequest*> allRequests() const;
    QStringList recentActivity() const;
    int seekerCount() const;
    int volunteerCount() const;
    int pendingCount() const;
    void save() const;

private:
    User *usersHead = nullptr;
    HelpRequest *requestsHead = nullptr;

    struct QueueNode {
        HelpRequest *data;
        QueueNode *next;
        explicit QueueNode(HelpRequest *r) : data(r), next(nullptr) {}
    };
    QueueNode *queueHead = nullptr;
    QueueNode *queueTail = nullptr;
    int queueCount = 0;

    struct StackNode {
        QString data;
        StackNode *next;
        StackNode(const QString &s, StackNode *n) : data(s), next(n) {}
    };
    StackNode *activityTop = nullptr;
    int activityCount = 0;

    void enqueue(HelpRequest *request);
    HelpRequest *dequeue();
    void pushActivity(const QString &message);
    bool skillMatchesRecursive(Skill *head, const QString &problemLower) const;
    void appendSkillRecursive(Skill *&head, Skill *node);
    void freeSkillsRecursive(Skill *head);
    void freeUsersRecursive(User *head);
    void freeRequestsRecursive(HelpRequest *head);
    void load();
    QString clean(const QString &value) const;
};
