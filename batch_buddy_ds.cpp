// ============================================================
//  Batch Buddy  -  Data Structures version
//  Linked List : users, requests, skills
//  Recursion   : search, count, print, append, remove, free, ratings
//  Stack       : activity log (newest first) + undo delete skill
//  Queue       : pending help requests (first come, first served)
// ============================================================
#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <algorithm>
#include <iomanip>
#include <cctype>
#include <ctime>
#include <cstdlib>
using namespace std;

// ---------------------------------------------------------------
//  Generic Stack (linked list based, LIFO)
// ---------------------------------------------------------------
template <typename T>
class Stack {
    struct Node {
        T data;
        Node* next;
        Node(const T& d, Node* n) : data(d), next(n) {}
    };
    Node* topNode = nullptr;
    int count = 0;
public:
    Stack() {}
    Stack(const Stack&) = delete;
    Stack& operator=(const Stack&) = delete;
    ~Stack() {
        while (topNode) { Node* t = topNode; topNode = topNode->next; delete t; }
    }
    void push(const T& v) { topNode = new Node(v, topNode); count++; }
    bool pop(T& out) {
        if (!topNode) return false;
        Node* t = topNode;
        out = t->data;
        topNode = t->next;
        delete t;
        count--;
        return true;
    }
    bool empty() const { return topNode == nullptr; }
    int size() const { return count; }
};

// ---------------------------------------------------------------
//  Generic Queue (linked list based, FIFO)
// ---------------------------------------------------------------
template <typename T>
class Queue {
    struct Node {
        T data;
        Node* next;
        Node(const T& d) : data(d), next(nullptr) {}
    };
    Node* head = nullptr;
    Node* tail = nullptr;
    int count = 0;
public:
    Queue() {}
    Queue(const Queue&) = delete;
    Queue& operator=(const Queue&) = delete;
    ~Queue() {
        while (head) { Node* t = head; head = head->next; delete t; }
    }
    void enqueue(const T& v) {
        Node* n = new Node(v);
        if (tail) tail->next = n; else head = n;
        tail = n;
        count++;
    }
    bool dequeue(T& out) {
        if (!head) return false;
        Node* t = head;
        out = t->data;
        head = t->next;
        if (!head) tail = nullptr;
        delete t;
        count--;
        return true;
    }
    bool empty() const { return head == nullptr; }
    int size() const { return count; }
};

// ---------------------------------------------------------------
//  Linked list nodes
// ---------------------------------------------------------------
struct Skill {
    string name, desc;
    Skill* next;
    Skill(const string& n, const string& d) : name(n), desc(d), next(nullptr) {}
};

struct User {
    string code, name, gender, contact, college, level, volunteerType;
    Skill* skills = nullptr;          // linked list of skills
    bool requestsClosed = false;
    bool isVolunteer = false;
    bool isSeeker = false;
    int helpedCount = 0;
    User* next = nullptr;
};

struct HelpRequest {
    string reqCode, seekerCode, seekerContact, seekerName, problem, preferredGender;
    string college, level, chosenVolunteer, volunteerCode, volunteerName;
    bool accepted = false, completed = false;
    long long startTime = 0;
    int seekerRating = 0, volunteerRating = 0;
    string seekerFeedback, volunteerFeedback;
    HelpRequest* next = nullptr;
};

// ---------------------------------------------------------------
//  Globals
// ---------------------------------------------------------------
User* usersHead = nullptr;
HelpRequest* reqHead = nullptr;
Queue<HelpRequest*> pendingQueue;     // waiting requests (FIFO)
Stack<string> activityLog;            // recent events (LIFO)

// ---------------------------------------------------------------
//  Small helpers
// ---------------------------------------------------------------
void clearScreen() {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

string readLine(const string& prompt) {
    cout << prompt;
    string s;
    if (!getline(cin, s)) exit(0);      // input closed (Ctrl+Z / Ctrl+D)
    return s;
}

void pauseScreen() {
    cout << "Press Enter to continue...";
    string d;
    if (!getline(cin, d)) exit(0);
}

string toLower(string s) {
    transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return (char)tolower(c); });
    return s;
}

// '|' and newlines would break the text files
string cleanText(string s) {
    for (char& c : s) if (c == '|' || c == '\n' || c == '\r') c = '/';
    return s;
}
// skills are stored as name:desc,name:desc  so also protect ':' and ','
string cleanSkillText(string s) {
    for (char& c : s) if (c == '|' || c == ':' || c == ',' || c == '\n' || c == '\r') c = ' ';
    return s;
}

int toInt(const string& s) {
    try { return stoi(s); }
    catch (...) { return 0; }
}

void logActivity(const string& msg) { activityLog.push(msg); }

// Recursive input check: asks again until the rating is 1..5
int readRating() {
    string s = readLine("Rating (1-5): ");
    if (s.size() == 1 && s[0] >= '1' && s[0] <= '5') return s[0] - '0';
    cout << "Please enter a number from 1 to 5.\n";
    return readRating();
}

// ---------------------------------------------------------------
//  Skills list  (all recursive)
// ---------------------------------------------------------------
Skill* appendSkill(Skill* head, Skill* node) {
    if (!head) return node;
    head->next = appendSkill(head->next, node);
    return head;
}

Skill* getSkillAt(Skill* head, int index) {
    if (!head || index < 0) return nullptr;
    if (index == 0) return head;
    return getSkillAt(head->next, index - 1);
}

// unlinks node number `index` and gives it back in `removed`
Skill* removeSkillAt(Skill* head, int index, Skill*& removed) {
    if (!head) return nullptr;
    if (index == 0) {
        removed = head;
        Skill* nx = head->next;
        head->next = nullptr;
        return nx;
    }
    head->next = removeSkillAt(head->next, index - 1, removed);
    return head;
}

void printSkills(Skill* head, int i = 1) {
    if (!head) return;
    cout << i << ") " << head->name << ": " << head->desc << "\n";
    printSkills(head->next, i + 1);
}

bool skillMatches(Skill* head, const string& problemLower) {
    if (!head) return false;
    if (problemLower.find(toLower(head->name)) != string::npos) return true;
    return skillMatches(head->next, problemLower);
}

string skillsToString(Skill* head) {
    if (!head) return "";
    string rest = skillsToString(head->next);
    return head->name + ":" + head->desc + (rest.empty() ? "" : "," + rest);
}

void freeSkills(Skill* head) {
    if (!head) return;
    freeSkills(head->next);
    delete head;
}

// ---------------------------------------------------------------
//  Users list  (recursive)
// ---------------------------------------------------------------
User* findUser(User* head, const string& code) {
    if (!head) return nullptr;
    if (head->code == code) return head;
    return findUser(head->next, code);
}

User* appendUser(User* head, User* node) {
    if (!head) return node;
    head->next = appendUser(head->next, node);
    return head;
}

User* removeUser(User* head, User* target) {
    if (!head) return nullptr;
    if (head == target) {
        User* nx = head->next;
        freeSkills(head->skills);
        delete head;
        return nx;
    }
    head->next = removeUser(head->next, target);
    return head;
}

void freeUsers(User* head) {
    if (!head) return;
    freeUsers(head->next);
    freeSkills(head->skills);
    delete head;
}

// ---------------------------------------------------------------
//  Requests list  (recursive)
// ---------------------------------------------------------------
HelpRequest* appendRequest(HelpRequest* head, HelpRequest* node) {
    if (!head) return node;
    head->next = appendRequest(head->next, node);
    return head;
}

int countRequests(HelpRequest* head) {
    if (!head) return 0;
    return 1 + countRequests(head->next);
}

void sumRatings(HelpRequest* head, const string& volunteerCode, int& sum, int& cnt) {
    if (!head) return;
    if (head->volunteerCode == volunteerCode && head->seekerRating > 0) {
        sum += head->seekerRating;
        cnt++;
    }
    sumRatings(head->next, volunteerCode, sum, cnt);
}

void freeRequests(HelpRequest* head) {
    if (!head) return;
    freeRequests(head->next);
    delete head;
}

// ---------------------------------------------------------------
//  Files
// ---------------------------------------------------------------
// keeps empty fields (the old getline version lost them)
vector<string> splitStr(const string& s, char d) {
    vector<string> parts;
    string cur;
    for (char c : s) {
        if (c == d) { parts.push_back(cur); cur.clear(); }
        else cur += c;
    }
    parts.push_back(cur);
    return parts;
}

void saveData() {
    ofstream vout("users.txt");
    for (User* u = usersHead; u; u = u->next) {
        vout << u->code << "|" << u->name << "|" << u->gender << "|" << u->contact << "|"
             << u->college << "|" << u->level << "|" << u->volunteerType << "|"
             << (u->requestsClosed ? "1" : "0") << "|"
             << (u->isVolunteer ? "1" : "0") << "|" << (u->isSeeker ? "1" : "0") << "|"
             << u->helpedCount << "|" << skillsToString(u->skills) << "|\n";
    }
    vout.close();

    ofstream rout("requests.txt");
    for (HelpRequest* r = reqHead; r; r = r->next) {
        rout << r->reqCode << "|" << r->seekerCode << "|" << r->seekerContact << "|" << r->seekerName << "|"
             << r->problem << "|" << r->preferredGender << "|" << r->college << "|"
             << r->level << "|" << r->chosenVolunteer << "|" << r->volunteerCode << "|"
             << r->volunteerName << "|" << (r->accepted ? "1" : "0") << "|"
             << (r->completed ? "1" : "0") << "|" << r->startTime << "|"
             << r->seekerRating << "|" << r->volunteerRating << "|"
             << r->seekerFeedback << "|" << r->volunteerFeedback << "|\n";
    }
    rout.close();
}

void loadData() {
    ifstream vin("users.txt");
    string line;
    while (getline(vin, line)) {
        if (line.empty()) continue;
        vector<string> p = splitStr(line, '|');
        if (p.size() < 12) continue;
        User* u = new User();
        u->code = p[0]; u->name = p[1]; u->gender = p[2]; u->contact = p[3];
        u->college = p[4]; u->level = p[5]; u->volunteerType = p[6];
        u->requestsClosed = (p[7] == "1");
        u->isVolunteer = (p[8] == "1");
        u->isSeeker = (p[9] == "1");
        u->helpedCount = toInt(p[10]);
        if (!p[11].empty()) {
            for (const string& pair : splitStr(p[11], ',')) {
                size_t pos = pair.find(':');
                if (pos != string::npos)
                    u->skills = appendSkill(u->skills, new Skill(pair.substr(0, pos), pair.substr(pos + 1)));
            }
        }
        usersHead = appendUser(usersHead, u);
    }
    vin.close();

    ifstream rin("requests.txt");
    while (getline(rin, line)) {
        if (line.empty()) continue;
        vector<string> p = splitStr(line, '|');
        if (p.size() < 18) continue;
        HelpRequest* r = new HelpRequest();
        r->reqCode = p[0]; r->seekerCode = p[1]; r->seekerContact = p[2]; r->seekerName = p[3];
        r->problem = p[4]; r->preferredGender = p[5]; r->college = p[6]; r->level = p[7];
        r->chosenVolunteer = p[8]; r->volunteerCode = p[9]; r->volunteerName = p[10];
        r->accepted = (p[11] == "1");
        r->completed = (p[12] == "1");
        r->startTime = p[13].empty() ? 0 : stoll(p[13]);
        r->seekerRating = toInt(p[14]);
        r->volunteerRating = toInt(p[15]);
        r->seekerFeedback = p[16];
        r->volunteerFeedback = p[17];
        reqHead = appendRequest(reqHead, r);
        if (!r->accepted && !r->completed) pendingQueue.enqueue(r);   // rebuild the queue
    }
    rin.close();
}

// ---------------------------------------------------------------
//  Matching
// ---------------------------------------------------------------
bool hasMatchingSkills(const User* user, const string& problem) {
    return skillMatches(user->skills, toLower(problem));
}

bool genderOk(const string& pref, const User* v) {
    string p = toLower(pref);
    return p.empty() || p == "any" || p == toLower(v->gender);
}

// ---------------------------------------------------------------
//  Registration / creating requests
// ---------------------------------------------------------------
User* readBasicInfo(const string& title, const string& presetCode = "") {
    cout << "--- " << title << " ---\n";
    string code = presetCode.empty() ? cleanText(readLine("Enter your code: ")) : cleanText(presetCode);
    if (code.empty()) { cout << "Code can't be empty!\n"; return nullptr; }
    if (findUser(usersHead, code)) { cout << "Code already exists!\n"; return nullptr; }

    User* u = new User();
    u->code = code;
    u->name = cleanText(readLine("Full name: "));
    u->gender = cleanText(readLine("Gender (Male/Female): "));
    u->contact = cleanText(readLine("How can we contact you? (Email, WhatsApp, Telegram, Moodle): "));
    u->college = cleanText(readLine("College: "));
    u->level = cleanText(readLine("Level (1-4): "));
    return u;
}

void collectVolunteerInfo(User* u) {
    cout << "What is your volunteer type?\n1) Student\n2) Teaching Assistant\n";
    string t = readLine("Choice: ");
    u->volunteerType = (t == "1") ? "Student" : "Teaching Assistant";
    u->isVolunteer = true;
    u->isSeeker = true;

    cout << "Add skills (empty line to finish):\n";
    while (true) {
        string name = cleanSkillText(readLine("Skill name: "));
        if (name.empty()) break;
        string desc = cleanSkillText(readLine("How does this help students?: "));
        u->skills = appendSkill(u->skills, new Skill(name, desc));
        cout << "Added: " << name << "\n";
    }
}

void createRequest(User* u) {
    HelpRequest* r = new HelpRequest();
    r->reqCode = "REQ" + to_string(countRequests(reqHead) + 1);
    r->seekerCode = u->code;
    r->seekerContact = u->contact;
    r->seekerName = u->name;
    r->college = u->college;
    r->level = u->level;

    r->problem = cleanText(readLine("What do you need help with? : "));
    if (r->problem.empty()) {
        cout << "Problem can't be empty. Request cancelled.\n";
        delete r;
        return;
    }
    r->preferredGender = cleanText(readLine("Preferred volunteer gender (Any/Male/Female): "));

    int matches = 0;
    for (User* v = usersHead; v; v = v->next) {
        if (v != u && v->isVolunteer && !v->requestsClosed &&
            genderOk(r->preferredGender, v) && hasMatchingSkills(v, r->problem)) {
            if (matches == 0) cout << "Available volunteers:\n";
            matches++;
            cout << v->name << " (" << v->code << ") - " << v->volunteerType
                 << " | Contact: " << v->contact << "\n";
            printSkills(v->skills);
            cout << "---\n";
        }
    }

    if (matches == 0) {
        cout << "No volunteers found yet. Request posted!\n";
    } else {
        string choice = cleanText(readLine("Choose volunteer code (Enter to send to all): "));
        if (!choice.empty()) {
            User* c = findUser(usersHead, choice);
            if (c && c->isVolunteer) r->chosenVolunteer = choice;
            else cout << "Unknown volunteer code, sending to all matches.\n";
        }
        cout << "Request sent to "
             << (r->chosenVolunteer.empty() ? "all matches" : r->chosenVolunteer) << "!\n";
    }

    reqHead = appendRequest(reqHead, r);
    pendingQueue.enqueue(r);                                   // join the waiting line
    logActivity(r->reqCode + " created by " + r->seekerName);
    saveData();
    cout << "Request created! ID: " << r->reqCode << "\n";
}

void registerVolunteer() {
    User* u = readBasicInfo("Register as Volunteer");
    if (!u) return;
    collectVolunteerInfo(u);
    usersHead = appendUser(usersHead, u);
    logActivity(u->name + " joined as volunteer");
    saveData();
    cout << "Registration successful! Welcome " << u->name << "\n";
}

void registerHelpSeeker(const string& presetCode = "") {
    User* u = readBasicInfo("Register & Request Help", presetCode);
    if (!u) return;
    u->isSeeker = true;
    usersHead = appendUser(usersHead, u);
    logActivity(u->name + " joined as seeker");
    saveData();
    createRequest(u);
}

// ---------------------------------------------------------------
//  Shared actions (used by both dashboards)
// ---------------------------------------------------------------
void completeRequest(HelpRequest* r) {
    r->completed = true;
    User* v = findUser(usersHead, r->volunteerCode);
    if (v) v->helpedCount++;
    logActivity(r->reqCode + " completed");
    saveData();
}

void markCompleted(User* u, bool asVolunteer) {
    clearScreen();
    cout << "--- Mark Requests as Completed ---\n";
    bool marked = false, any = false;
    for (HelpRequest* r = reqHead; r; r = r->next) {
        bool mine = asVolunteer ? (r->volunteerCode == u->code) : (r->seekerCode == u->code);
        if (mine && r->accepted && !r->completed) {
            any = true;
            cout << "ID: " << r->reqCode << "\nName: "
                 << (asVolunteer ? r->seekerName : r->volunteerName) << "\n";
            if (readLine("Mark as completed? (1=Yes): ") == "1") {
                completeRequest(r);
                marked = true;
                cout << "Marked as completed!\n";
            }
        }
    }
    if (!any) cout << "No accepted requests to complete.\n";
    else if (!marked) cout << "Nothing marked.\n";
    pauseScreen();
}

// asSeeker = true  -> I rate the volunteer
// asSeeker = false -> I (volunteer) rate the seeker
void rateFlow(User* u, bool asSeeker) {
    clearScreen();
    cout << (asSeeker ? "--- Rate Volunteer ---\n" : "--- Rate Seeker ---\n");
    bool found = false;
    for (HelpRequest* r = reqHead; r; r = r->next) {
        bool mine = asSeeker ? (r->seekerCode == u->code) : (r->volunteerCode == u->code);
        int given = asSeeker ? r->seekerRating : r->volunteerRating;
        if (mine && r->completed && given == 0) {
            cout << "ID: " << r->reqCode << " - "
                 << (asSeeker ? r->volunteerName : r->seekerName) << "\n";
            found = true;
        }
    }
    if (!found) {
        cout << "No completed requests available for rating.\n";
        pauseScreen();
        return;
    }
    string id = readLine("Enter request ID to rate: ");
    for (HelpRequest* r = reqHead; r; r = r->next) {
        bool mine = asSeeker ? (r->seekerCode == u->code) : (r->volunteerCode == u->code);
        int given = asSeeker ? r->seekerRating : r->volunteerRating;
        if (mine && r->reqCode == id && r->completed && given == 0) {
            int rating = readRating();
            string fb = cleanText(readLine("Feedback: "));
            if (asSeeker) { r->seekerRating = rating; r->seekerFeedback = fb; }
            else { r->volunteerRating = rating; r->volunteerFeedback = fb; }
            logActivity(r->reqCode + " rated " + to_string(rating) + "/5");
            saveData();
            cout << "Thank you for your rating!\n";
            pauseScreen();
            return;
        }
    }
    cout << "Request not found.\n";
    pauseScreen();
}

void showRequests(User* u, bool asVolunteer) {
    clearScreen();
    cout << (asVolunteer ? "--- My Requests (as Volunteer) ---\n" : "--- My Requests (as Seeker) ---\n");
    bool has = false;
    for (HelpRequest* r = reqHead; r; r = r->next) {
        bool mine = asVolunteer ? (r->volunteerCode == u->code) : (r->seekerCode == u->code);
        if (!mine) continue;
        has = true;
        cout << "\nID: " << r->reqCode << "\nProblem: " << r->problem << "\n";
        if (asVolunteer) {
            cout << "Seeker: " << r->seekerName << " (" << r->seekerCode << ")\n"
                 << "Contact: " << r->seekerContact << "\n";
        } else if (!r->volunteerCode.empty()) {
            User* v = findUser(usersHead, r->volunteerCode);
            cout << "Volunteer: " << r->volunteerName << " (" << r->volunteerCode << ")\n";
            if (v) cout << "Contact: " << v->contact << "\n";
        }
        cout << "Status: " << (r->completed ? "Completed" : (r->accepted ? "Accepted" : "Pending")) << "\n";
    }
    if (!has) cout << "No requests found.\n";
    pauseScreen();
}

// ---------------------------------------------------------------
//  Queue in action: volunteer reviews the waiting line
// ---------------------------------------------------------------
void reviewPendingRequests(User* v) {
    clearScreen();
    if (v->requestsClosed) {
        cout << "Your availability is Closed. Open it first (option 9).\n";
        pauseScreen();
        return;
    }

    int n = pendingQueue.size();          // go through the line exactly once
    bool accepted = false, stop = false, any = false;

    for (int i = 0; i < n; i++) {
        HelpRequest* r = nullptr;
        pendingQueue.dequeue(r);

        bool relevant = !accepted && !stop &&
                        r->seekerCode != v->code &&
                        (r->chosenVolunteer.empty() || r->chosenVolunteer == v->code) &&
                        hasMatchingSkills(v, r->problem);

        if (!relevant) { pendingQueue.enqueue(r); continue; }   // back of the line, same order

        any = true;
        clearScreen();
        cout << "--- New Help Request (" << r->reqCode << ") ---\n";
        cout << "From: " << r->seekerName << "\nContact: " << r->seekerContact
             << "\nID: (" << r->seekerCode << ")\n";
        cout << "Problem: " << r->problem << "\n";
        cout << "College: " << r->college << "\nLevel: " << r->level << "\n";
        string ans = readLine("Accept? (1=Yes, 0=Skip, q=Stop): ");

        if (ans == "1") {
            r->accepted = true;
            r->volunteerCode = v->code;
            r->volunteerName = v->name;
            r->startTime = (long long)time(nullptr);
            logActivity(r->reqCode + " accepted by " + v->name);
            saveData();
            cout << "Request accepted! The seeker will contact you using your contact info.\n";
            accepted = true;               // not enqueued again: it left the line
            pauseScreen();
        } else {
            if (ans == "q" || ans == "Q") stop = true;
            pendingQueue.enqueue(r);       // skipped -> goes to the back
        }
    }
    if (!any) {
        cout << "No matching requests available.\n";
        pauseScreen();
    }
}

// ---------------------------------------------------------------
//  Stack in action: undo delete skill
// ---------------------------------------------------------------
void manageSkills(User* u) {
    Stack<pair<string, string>> deletedSkills;
    while (true) {
        clearScreen();
        cout << "--- Manage Skills ---\nYour Skills:\n";
        if (!u->skills) cout << "(none)\n"; else printSkills(u->skills);
        cout << "\n1) Add\n2) Edit\n3) Delete\n4) Undo last delete\n5) Back\n";
        string opt = readLine("Choice: ");

        if (opt == "1") {
            string name = cleanSkillText(readLine("Skill name: "));
            if (!name.empty()) {
                string desc = cleanSkillText(readLine("Description: "));
                u->skills = appendSkill(u->skills, new Skill(name, desc));
                saveData();
                cout << "Added successfully!\n";
            }
        }
        else if (opt == "2") {
            int num = toInt(readLine("Enter skill number to edit: ")) - 1;
            Skill* s = getSkillAt(u->skills, num);
            if (s) {
                string name = cleanSkillText(readLine("New name: "));
                string desc = cleanSkillText(readLine("New description: "));
                if (!name.empty()) { s->name = name; s->desc = desc; saveData(); cout << "Updated!\n"; }
            } else cout << "Invalid skill number!\n";
        }
        else if (opt == "3") {
            int num = toInt(readLine("Enter skill number to delete: ")) - 1;
            Skill* removed = nullptr;
            u->skills = removeSkillAt(u->skills, num, removed);
            if (removed) {
                deletedSkills.push(make_pair(removed->name, removed->desc));   // remember for undo
                delete removed;
                saveData();
                cout << "Deleted! (you can undo it)\n";
            } else cout << "Invalid skill number!\n";
        }
        else if (opt == "4") {
            pair<string, string> p;
            if (deletedSkills.pop(p)) {
                u->skills = appendSkill(u->skills, new Skill(p.first, p.second));
                saveData();
                cout << "Restored: " << p.first << "\n";
            } else cout << "Nothing to undo.\n";
        }
        else if (opt == "5") return;
        pauseScreen();
    }
}

// ---------------------------------------------------------------
//  Dashboards
// ---------------------------------------------------------------
void volunteerDashboard(User* u) {
    while (true) {
        clearScreen();
        int sum = 0, cnt = 0;
        sumRatings(reqHead, u->code, sum, cnt);

        cout << "--- Volunteer Dashboard ---\n";
        cout << "Name: " << u->name << " (" << u->code << ")\n";
        cout << "Type: " << u->volunteerType << "\n";
        cout << "Status: " << (u->requestsClosed ? "Closed" : "Open") << " | Helped: " << u->helpedCount << "\n";
        cout << "Rating: ";
        if (cnt) cout << fixed << setprecision(1) << (double)sum / cnt << "/5 (" << cnt << " reviews)\n";
        else cout << "no ratings yet\n";
        cout << "\n1) Manage skills\n2) View new requests\n3) My requests (as Volunteer)\n"
             << "4) My requests (as Seeker)\n5) Mark requests completed\n6) Rate seekers\n"
             << "7) Rate volunteer (when I sought help)\n8) Request help\n"
             << "9) Toggle availability\n10) Delete account\n11) Logout\n";
        string choice = readLine("Choice: ");

        if (choice == "1") manageSkills(u);
        else if (choice == "2") reviewPendingRequests(u);
        else if (choice == "3") showRequests(u, true);
        else if (choice == "4") showRequests(u, false);
        else if (choice == "5") markCompleted(u, true);
        else if (choice == "6") rateFlow(u, false);
        else if (choice == "7") rateFlow(u, true);
        else if (choice == "8") { clearScreen(); createRequest(u); pauseScreen(); }
        else if (choice == "9") {
            u->requestsClosed = !u->requestsClosed;
            saveData();
            cout << "Availability: " << (u->requestsClosed ? "Closed" : "Open") << "\n";
            pauseScreen();
        }
        else if (choice == "10") {
            if (readLine("Are you sure you want to delete your account? (1=Yes, 0=No): ") == "1") {
                usersHead = removeUser(usersHead, u);   // u is gone after this line
                saveData();
                cout << "Account deleted!\n";
                pauseScreen();
                return;
            }
        }
        else if (choice == "11") return;
    }
}

void seekerDashboard(User* u) {
    while (true) {
        clearScreen();
        cout << "--- Seeker Dashboard ---\n";
        cout << "Name: " << u->name << "\nID: (" << u->code << ")\n\n";
        cout << "1) My requests\n2) New request\n3) Mark requests completed\n"
             << "4) Rate volunteer\n5) Become volunteer\n6) Logout\n";
        string choice = readLine("Choice: ");

        if (choice == "1") showRequests(u, false);
        else if (choice == "2") { clearScreen(); createRequest(u); pauseScreen(); }
        else if (choice == "3") markCompleted(u, false);
        else if (choice == "4") rateFlow(u, true);
        else if (choice == "5") {
            collectVolunteerInfo(u);
            saveData();
            cout << "You are now a volunteer too! You can still request help.\n";
            pauseScreen();
            return;   // go back to the main menu, next login opens the volunteer dashboard
        }
        else if (choice == "6") return;
    }
}

// ---------------------------------------------------------------
//  Admin
// ---------------------------------------------------------------
void printActivityLog() {
    Stack<string> temp;
    string s;
    int shown = 0;
    while (activityLog.pop(s)) {            // newest first
        if (shown++ < 10) cout << "* " << s << "\n";
        temp.push(s);
    }
    while (temp.pop(s)) activityLog.push(s); // put everything back in the same order
    if (shown == 0) cout << "(no activity this session)\n";
}

void adminPanel() {
    clearScreen();
    string pass = readLine("Admin Password: ");
    if (pass != "admin123") {
        cout << "Access denied!\n";
        pauseScreen();
        return;
    }

    clearScreen();
    int seekers = 0, volunteers = 0;
    for (User* u = usersHead; u; u = u->next) {
        if (u->isSeeker && !u->isVolunteer) seekers++;
        if (u->isVolunteer) volunteers++;
    }
    cout << "=== ADMIN DASHBOARD ===\n";
    cout << "Seekers: " << seekers << " | Volunteers: " << volunteers
         << " | Requests: " << countRequests(reqHead)
         << " | Waiting in queue: " << pendingQueue.size() << "\n";
    cout << "------------------------------\n";

    cout << "=== RECENT ACTIVITY (stack, newest first) ===\n";
    printActivityLog();
    cout << "------------------------------\n";

    cout << "=== VOLUNTEERS ===\n";
    for (User* u = usersHead; u; u = u->next) {
        if (!u->isVolunteer) continue;
        int sum = 0, cnt = 0;
        sumRatings(reqHead, u->code, sum, cnt);
        cout << "Name: " << u->name << " (" << u->code << ")\nType: " << u->volunteerType
             << "\nContact: " << u->contact << "\nCollege: " << u->college << " | Level: " << u->level << "\n";
        cout << "Helped: " << u->helpedCount << " students | Avg rating: ";
        if (cnt) cout << fixed << setprecision(1) << (double)sum / cnt << "/5\n"; else cout << "-\n";

        bool hasHelp = false;
        for (HelpRequest* r = reqHead; r; r = r->next) {
            if (r->volunteerCode != u->code) continue;
            hasHelp = true;
            cout << "  Helped " << r->seekerName << " with: " << r->problem << "\n";
            if (r->seekerRating > 0)
                cout << "  Seeker rating: " << r->seekerRating << "/5 - " << r->seekerFeedback << "\n";
            if (r->volunteerRating > 0)
                cout << "  Volunteer rating: " << r->volunteerRating << "/5 - " << r->volunteerFeedback << "\n";
        }
        if (!hasHelp) cout << "  No help provided yet\n";
        cout << "------------------------------\n";
    }

    cout << "=== HELP SEEKERS ===\n";
    for (User* u = usersHead; u; u = u->next) {
        if (u->isSeeker && !u->isVolunteer) {
            cout << "Name: " << u->name << " (" << u->code << ")\nContact: " << u->contact
                 << "\nCollege: " << u->college << " | Level: " << u->level << "\n";
            cout << "------------------------------\n";
        }
    }
    pauseScreen();
}

// ---------------------------------------------------------------
//  Main
// ---------------------------------------------------------------
void showWelcome() {
    clearScreen();
    cout << "==========================================\n";
    cout << "              Batch Buddy                 \n";
    cout << "         Community Skill Sharing          \n";
    cout << "==========================================\n";
}

int main() {
    loadData();

    while (true) {
        showWelcome();
        cout << "Main Menu:\n1) Open my account\n2) Register as volunteer\n"
             << "3) I need help (register)\n4) Admin panel\n0) Exit\n";
        string choice = readLine("Enter choice: ");

        if (choice == "1") {
            User* u = findUser(usersHead, readLine("Enter your code: "));
            if (!u) { cout << "Account not found!\n"; pauseScreen(); continue; }
            if (u->isVolunteer) volunteerDashboard(u);
            else seekerDashboard(u);
        }
        else if (choice == "2") { registerVolunteer(); pauseScreen(); }
        else if (choice == "3") {
            string code = readLine("Enter your code: ");
            User* u = findUser(usersHead, code);
            if (!u) registerHelpSeeker(code);
            else { clearScreen(); createRequest(u); }
            pauseScreen();
        }
        else if (choice == "4") adminPanel();
        else if (choice == "0") break;
        else { cout << "Invalid choice!\n"; pauseScreen(); }
    }

    freeUsers(usersHead);
    freeRequests(reqHead);
    return 0;
}
