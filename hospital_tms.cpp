// ============================================================
// HOSPITAL TOKEN MANAGEMENT SYSTEM
// DSA Lab Project
//
// TEST_MODE guard: When defined as 1, main() is excluded and
// test-specific file names are used so the test suite can include
// this file directly without corrupting real data.
#ifndef TEST_MODE
#define TEST_MODE 0
#endif

//
// DSA Concepts Used:
//   Priority Queue  (singly linked list) — Emergency patients served first
//   Regular Queue   (singly linked list) — FIFO for regular patients
//   History Stack   (singly linked list) — Tracks served/cancelled patients
//   Doctor List     (doubly linked list) — Doctor records
//   Arrays                              — Patient storage (replaces vectors)
//   Insertion Sort + Binary Search      — Find patients by token number
//   Linear Search                       — Find patients by name
//   File Handling   (CSV files)         — Persistent data storage
// ============================================================

// ---- STANDARD LIBRARY INCLUDES ----
// Each #include brings in a set of ready-made functions we need.
#include <iostream>   // cin, cout  — reading input and printing output
#include <iomanip>    // setw, left — aligning text in table columns
#include <fstream>    // ifstream, ofstream — reading and writing files
#include <sstream>    // stringstream — used to split CSV lines by comma
#include <string>     // the string type
#include <cstdlib>    // system(), atoi() — clear screen, convert strings to int
#include <ctime>      // time(), localtime(), strftime() — getting the current time
using namespace std;  // lets us write "cout" instead of "std::cout", etc.

// ============================================================
// WINDOWS / LINUX COMPATIBILITY BLOCK
//
// Our program uses Windows console functions to print coloured
// text. These functions do not exist on Linux or Mac.
//
// This block checks which OS we are compiling on:
//   - On Windows (#ifdef _WIN32 is true): we include the real
//     Windows header and use the real functions.
//   - On Linux/Mac (the #else branch): we define "fake" versions
//     of those Windows functions that do nothing. This way the
//     rest of the code compiles and runs on all platforms without
//     any changes — it just won't show colours on Linux/Mac.
// ============================================================
#ifdef _WIN32
    // We are on Windows — include the real Windows API
    #ifndef NOMINMAX
    #define NOMINMAX            // Stops Windows from redefining min() and max()
    #endif
    #define WIN32_LEAN_AND_MEAN // Include only the small, essential part of Windows
    #include <windows.h>        // Gives us SetConsoleTextAttribute, Sleep, etc.
#else
    // We are on Linux or Mac — define our own versions of Windows things
    #include <unistd.h>             // usleep() lives here on Linux

    // Windows uses a type called WORD (an unsigned 16-bit integer) for colour
    // codes. We define it ourselves so the rest of the code still compiles.
    typedef unsigned short WORD;

    // These are the colour flag constants that Windows uses.
    // We copy the same values so our colorAttribute() function works.
    #define FOREGROUND_RED       0x0004   // bit flag for red text
    #define FOREGROUND_GREEN     0x0002   // bit flag for green text
    #define FOREGROUND_BLUE      0x0001   // bit flag for blue text
    #define FOREGROUND_INTENSITY 0x0008   // makes the colour bright/bold
    #define BACKGROUND_BLUE      0x0010   // bit flag for blue background

    // Windows Sleep(ms) pauses for ms milliseconds.
    // Linux usleep(us) pauses for us microseconds, so we multiply by 1000.
    static void Sleep(unsigned int ms) { usleep(ms * 1000); }

    // On Linux there is no "console handle". We create fake functions
    // that accept the same arguments but do absolutely nothing.
    static void* GetStdHandle(int)                    { return nullptr; }
    static void  SetConsoleTextAttribute(void*, WORD) {}   // does nothing
    #define STD_OUTPUT_HANDLE 0
#endif

// ============================================================
// CONSTANTS
// Fixed numbers used throughout the program.
// Using named constants makes the code easier to read and change.
// ============================================================
const int MAX_PATIENTS    = 500;   // Maximum patients we can store in memory
const int MAX_HISTORY     = 1000;  // Maximum history entries (served + cancelled)
const int MAX_DOCTORS     = 50;    // Maximum doctors we can store
const int MAX_DEPARTMENTS = 6;     // Number of valid department names

// The only valid department names — used to check user input
const string DEPARTMENTS[MAX_DEPARTMENTS] = {
    "Cardiology", "Neurology", "Orthopedics",
    "Pediatrics", "Emergency", "General"
};

// ============================================================
// DATA STRUCTURES — Plain Structs
// A struct is a simple container that groups related data together.
// Think of it like a row in a spreadsheet.
// ============================================================

// All information about one patient
struct Patient {
    int    tokenNumber;      // Unique ID given at registration (e.g. 1001)
    string name;             // Full name
    int    age;              // Age in years (1–120)
    string contactNumber;    // Phone number
    string type;             // "Regular" or "Emergency"
    string department;       // e.g. "Cardiology", "Pediatrics"
    string assignedDoctor;   // Doctor's name once assigned ("Unassigned" by default)
    string arrivalTime;      // Time registered, "HH:MM" format (e.g. "14:30")
    string status;           // "Waiting", "Served", or "Cancelled"
};

// All information about one doctor
struct Doctor {
    int    doctorID;         // Unique ID number
    string name;             // Full name
    string specialization;   // What they specialise in (e.g. "Heart Surgery")
    string department;       // Which department they work in
    bool   isAvailable;      // true = can see a patient, false = currently busy
};

// ---- LINKED LIST NODE TYPES ----
// A linked list is a chain of nodes. Each node holds some data
// AND a pointer (an address) to the next node in the chain.
// The last node's "next" pointer is set to nullptr (points nowhere).

// Node used by the Priority Queue, Regular Queue, and History Stack.
// All three use a SINGLY linked list: each node only points FORWARD.
struct Node {
    Patient data;       // The patient stored at this link in the chain
    int     priority;   // 1 = Emergency (served first),  2 = Regular
    Node*   next;       // Address of the NEXT node (nullptr if this is the last)
};

// Node used by the Doctor List.
// This is a DOUBLY linked list: each node points BOTH forward and backward.
// This lets us efficiently remove any node without scanning from the start.
struct DoctorNode {
    Doctor      data;  // The doctor stored at this link
    DoctorNode* prev;  // Address of the PREVIOUS node (nullptr if this is first)
    DoctorNode* next;  // Address of the NEXT node     (nullptr if this is last)
};

// ============================================================
// FORWARD DECLARATIONS
// C++ needs to know a function exists before it can be called.
// We list them here so the classes below (which call these functions)
// will compile without errors. The full definitions come later.
// ============================================================

// ---- Utility ----
string trim(const string& s);
string toLower(const string& s);
bool   isValidName(const string& name);
bool   isValidAge(int age);
bool   isValidContact(const string& contact);
bool   isValidDepartment(const string& department);
int    readIntInRange(const string& prompt, int minVal, int maxVal);
string readName(const string& prompt);
string readContact(const string& prompt);
string readDepartment();
string currentTimeHHMM();
int    estimateWaitMinutes(const string& arrival);
bool   confirm(const string& prompt);

// ---- UI / Display ----
enum Color { RED, GREEN, YELLOW, CYAN, MAGENTA, WHITE, BRIGHT_WHITE };
void setColor(Color c);
void resetColor();
void clearScreen();
void pauseScreen();
void drawBox(const string& title, int width);
void drawDivider(int width);
void drawSectionHeader(const string& text);
void drawTableRow(const string cells[], const int widths[], int count);
void showMainMenu();
void getInput(const string& prompt, string& out);
void showSuccess(const string& message);
void showError(const string& message);
void showWarning(const string& message);
void showInfo(const string& message);
void showLoading(const string& label);
void showPatientCard(const Patient& patient);
void showNowServing(const Patient& patient);
void showPatientTable(const Patient patients[], int count);
void showDoctorTable(const Doctor doctors[], int count);


// ============================================================
// CLASS: RegularQueue  (FIFO — First In, First Out)
//
// Regular patients join at the BACK and leave from the FRONT,
// just like a real queue at a reception desk.
// Internally built as a singly linked list.
// ============================================================
class RegularQueue {
private:
    Node* frontNode;   // Pointer to the FRONT (next patient to be served)
    Node* rearNode;    // Pointer to the REAR  (most recently joined patient)
    int   count;       // How many patients are currently in the queue

public:
    // Constructor: initialise empty queue
    RegularQueue() : frontNode(nullptr), rearNode(nullptr), count(0) {}

    // Destructor: when the object is destroyed, free all nodes to avoid memory leaks
    ~RegularQueue() { clear(); }

    // ---- ENQUEUE: Add a patient to the BACK ----
    void enqueue(const Patient& patient) {
        // "new Node" creates a node on the heap (dynamic memory).
        // "new" returns the address of the newly created node.
        Node* node     = new Node;
        node->data     = patient;
        node->priority = 2;        // Regular patients have priority 2
        node->next     = nullptr;  // This will be the last node, so next = null

        if (rearNode == nullptr) {
            // Queue was empty — the new node is both front and rear
            frontNode = rearNode = node;
        } else {
            // Attach the new node after the current rear, then update rear
            rearNode->next = node;
            rearNode       = node;
        }
        count++;
    }

    // ---- DEQUEUE: Remove and return the patient at the FRONT ----
    // Returns true if a patient was removed, false if the queue was already empty.
    bool dequeue(Patient& out) {
        if (isEmpty()) return false;

        Node* temp    = frontNode;         // Remember the front node
        out           = temp->data;        // Copy patient data to the caller
        frontNode     = frontNode->next;   // Advance the front pointer one step

        if (frontNode == nullptr) {
            // Queue is now empty — the rear pointer must also be null
            rearNode = nullptr;
        }

        delete temp;   // Free the memory of the old front node (avoid memory leak)
        count--;
        return true;
    }

    // ---- PEEK: Look at the front patient WITHOUT removing them ----
    bool peek(Patient& out) const {
        if (isEmpty()) return false;
        out = frontNode->data;
        return true;
    }

    bool isEmpty() const { return frontNode == nullptr; }
    int  size()    const { return count; }

    // ---- REMOVE BY TOKEN: Remove a specific patient anywhere in the queue ----
    // Needed when cancelling a token or when the priority queue calls them.
    bool removeByToken(int token, Patient& out) {
        Node* cur  = frontNode;   // Start scanning from the front
        Node* prev = nullptr;     // Keep track of the previous node

        while (cur != nullptr) {
            if (cur->data.tokenNumber == token) {
                out = cur->data;

                // Unlink cur from the chain
                if (prev == nullptr) {
                    frontNode = cur->next;   // Removing the front node
                } else {
                    prev->next = cur->next;  // Skip over cur
                }

                if (cur == rearNode) {
                    rearNode = prev;         // Removing the rear — update it
                }

                delete cur;
                count--;
                return true;
            }
            prev = cur;
            cur  = cur->next;
        }
        return false;   // Token was not found
    }

    // ---- CLEAR: Remove all patients and free all memory ----
    void clear() {
        Patient p;
        while (dequeue(p)) {}   // Keep dequeuing until the queue is empty
    }

    // ---- DISPLAY: Show all waiting patients as a formatted table ----
    void display() const {
        Patient arr[MAX_PATIENTS];
        int n = toArray(arr, MAX_PATIENTS);
        showPatientTable(arr, n);
    }

    // ---- TO ARRAY: Copy all patients into a plain array ----
    // Returns how many patients were copied.
    int toArray(Patient arr[], int maxCount) const {
        int n = 0;
        for (Node* cur = frontNode; cur != nullptr && n < maxCount; cur = cur->next) {
            arr[n++] = cur->data;
        }
        return n;
    }
};


// ============================================================
// CLASS: PriorityQueue  (Sorted Singly Linked List)
//
// Emergency patients (priority 1) are ALWAYS placed before
// Regular patients (priority 2), regardless of arrival time.
// The list is kept sorted by priority: lowest number = served first.
// ============================================================
class PriorityQueue {
private:
    Node* head;   // The patient with the HIGHEST priority (served next)
    int   count;

public:
    PriorityQueue() : head(nullptr), count(0) {}
    ~PriorityQueue() { clear(); }

    // ---- INSERT: Add a patient in priority order ----
    // Lower priority number = served sooner (1 before 2).
    void insert(const Patient& patient, int priority) {
        Node* node     = new Node;
        node->data     = patient;
        node->priority = priority;
        node->next     = nullptr;

        if (head == nullptr || priority < head->priority) {
            // New node goes at the front (highest priority so far)
            node->next = head;
            head       = node;
        } else {
            // Scan forward to find the correct insertion position.
            // We stop just before a node with a HIGHER priority number.
            Node* cur = head;
            while (cur->next != nullptr && cur->next->priority <= priority) {
                cur = cur->next;
            }
            // Insert node between cur and cur->next
            node->next = cur->next;
            cur->next  = node;
        }
        count++;
    }

    // ---- REMOVE: Take out and return the highest-priority patient ----
    bool remove(Patient& out) {
        if (isEmpty()) return false;

        Node* temp = head;
        out        = temp->data;
        head       = head->next;   // head now points to the second patient

        delete temp;
        count--;
        return true;
    }

    bool peek(Patient& out) const {
        if (isEmpty()) return false;
        out = head->data;
        return true;
    }

    bool isEmpty() const { return head == nullptr; }
    int  size()    const { return count; }

    // ---- REMOVE BY TOKEN: Remove a specific patient ----
    bool removeByToken(int token, Patient& out) {
        Node* cur  = head;
        Node* prev = nullptr;

        while (cur != nullptr) {
            if (cur->data.tokenNumber == token) {
                out = cur->data;
                if (prev == nullptr) head       = cur->next;
                else                 prev->next = cur->next;
                delete cur;
                count--;
                return true;
            }
            prev = cur;
            cur  = cur->next;
        }
        return false;
    }

    void clear() {
        Patient p;
        while (remove(p)) {}
    }

    void display() const {
        Patient arr[MAX_PATIENTS];
        int n = toArray(arr, MAX_PATIENTS);
        showPatientTable(arr, n);
    }

    int toArray(Patient arr[], int maxCount) const {
        int n = 0;
        for (Node* cur = head; cur != nullptr && n < maxCount; cur = cur->next) {
            arr[n++] = cur->data;
        }
        return n;
    }

    // Count how many waiting patients have a specific type ("Regular"/"Emergency")
    int countByType(const string& type) const {
        int total = 0;
        for (Node* cur = head; cur != nullptr; cur = cur->next) {
            if (cur->data.type == type) total++;
        }
        return total;
    }
};


// ============================================================
// CLASS: HistoryStack  (LIFO — Last In, First Out)
//
// Every patient who is served or cancelled is "pushed" here.
// The most recently served patient is always on top.
// Think of it like a stack of paper — you take from the top.
// Built as a singly linked list.
// ============================================================
class HistoryStack {
private:
    Node* topNode;   // The most recently added record (top of the stack)
    int   count;

public:
    HistoryStack() : topNode(nullptr), count(0) {}
    ~HistoryStack() { clear(); }

    // ---- PUSH: Place a patient record on top of the stack ----
    void push(const Patient& patient) {
        Node* node        = new Node;
        node->data        = patient;
        node->priority    = 0;        // Not used in the stack; set to 0
        node->next        = topNode;  // New node's next = old top
        topNode           = node;     // New node becomes the new top
        count++;
    }

    // ---- POP: Remove and return the top record ----
    bool pop(Patient& out) {
        if (isEmpty()) return false;

        Node* temp = topNode;
        out        = temp->data;
        topNode    = topNode->next;   // Move the top pointer down one level

        delete temp;
        count--;
        return true;
    }

    // ---- PEEK: Look at the top record without removing it ----
    bool peek(Patient& out) const {
        if (isEmpty()) return false;
        out = topNode->data;
        return true;
    }

    bool isEmpty() const { return topNode == nullptr; }
    int  size()    const { return count; }

    void display() const {
        Patient arr[MAX_HISTORY];
        int n = toArray(arr, MAX_HISTORY);
        showPatientTable(arr, n);
    }

    // ---- DISPLAY BY STATUS: Only show records matching a given status ----
    void displayByStatus(const string& status) const {
        Patient filtered[MAX_HISTORY];
        int n = 0;

        // Walk through all nodes and collect only the matching ones
        for (Node* cur = topNode; cur != nullptr && n < MAX_HISTORY; cur = cur->next) {
            if (cur->data.status == status) {
                filtered[n++] = cur->data;
            }
        }
        showPatientTable(filtered, n);
    }

    void clear() {
        Patient p;
        while (pop(p)) {}
    }

    int toArray(Patient arr[], int maxCount) const {
        int n = 0;
        for (Node* cur = topNode; cur != nullptr && n < maxCount; cur = cur->next) {
            arr[n++] = cur->data;
        }
        return n;
    }
};


// ============================================================
// CLASS: DoctorList  (Doubly Linked List)
//
// A doubly linked list differs from a singly linked list because
// each node knows BOTH its previous and next neighbours.
// Benefit: to remove a node we do NOT need to scan from the head
// to find the node before it — we can unlink it immediately.
// ============================================================
class DoctorList {
private:
    DoctorNode* head;   // First doctor in the list
    DoctorNode* tail;   // Last  doctor in the list
    int         count;

public:
    DoctorList() : head(nullptr), tail(nullptr), count(0) {}
    ~DoctorList() { clear(); }

    // ---- ADD DOCTOR: Append to the end of the list ----
    // Returns false if a doctor with the same ID already exists (no duplicates).
    bool addDoctor(const Doctor& doctor) {
        // Check for a duplicate ID first
        if (findDoctorConst(doctor.doctorID) != nullptr) return false;

        DoctorNode* node = new DoctorNode;
        node->data       = doctor;
        node->prev       = tail;       // New node's prev = current tail
        node->next       = nullptr;    // New node is last, so next = null

        if (tail != nullptr) {
            tail->next = node;   // Old tail now points forward to the new node
        } else {
            head = node;         // List was empty — new node is also the head
        }
        tail = node;             // New node is now the tail
        count++;
        return true;
    }

    // ---- REMOVE DOCTOR: Remove by ID ----
    bool removeDoctor(int doctorID) {
        for (DoctorNode* cur = head; cur != nullptr; cur = cur->next) {
            if (cur->data.doctorID == doctorID) {
                // Unlink cur from both directions
                if (cur->prev != nullptr) cur->prev->next = cur->next;
                else                      head             = cur->next;  // cur was head

                if (cur->next != nullptr) cur->next->prev = cur->prev;
                else                      tail             = cur->prev;  // cur was tail

                delete cur;
                count--;
                return true;
            }
        }
        return false;   // Doctor not found
    }

    // ---- FIND DOCTOR (modifiable): Returns a pointer so caller can edit fields ----
    Doctor* findDoctor(int doctorID) {
        for (DoctorNode* cur = head; cur != nullptr; cur = cur->next) {
            if (cur->data.doctorID == doctorID) return &cur->data;
        }
        return nullptr;
    }

    // ---- FIND DOCTOR (read-only): Used when we must not change anything ----
    const Doctor* findDoctorConst(int doctorID) const {
        for (const DoctorNode* cur = head; cur != nullptr; cur = cur->next) {
            if (cur->data.doctorID == doctorID) return &cur->data;
        }
        return nullptr;
    }

    // ---- TOGGLE AVAILABILITY: Flip the available/busy flag ----
    bool toggleAvailability(int doctorID) {
        Doctor* d = findDoctor(doctorID);
        if (d == nullptr) return false;
        d->isAvailable = !d->isAvailable;   // ! flips true→false and false→true
        return true;
    }

    // ---- DISPLAY ALL doctors as a table ----
    void displayAll() const {
        Doctor arr[MAX_DOCTORS];
        int n = toArray(arr, MAX_DOCTORS);
        showDoctorTable(arr, n);
    }

    // ---- DISPLAY BY DEPARTMENT: Only doctors from one department ----
    void displayByDepartment(const string& department) const {
        Doctor filtered[MAX_DOCTORS];
        int n = 0;
        for (DoctorNode* cur = head; cur != nullptr && n < MAX_DOCTORS; cur = cur->next) {
            if (cur->data.department == department) filtered[n++] = cur->data;
        }
        showDoctorTable(filtered, n);
    }

    // ---- FIND AVAILABLE BY DEPARTMENT: Get the first free doctor in a dept ----
    Doctor* findAvailableByDepartment(const string& department) {
        for (DoctorNode* cur = head; cur != nullptr; cur = cur->next) {
            if (cur->data.department == department && cur->data.isAvailable) {
                return &cur->data;   // Found one — return its address
            }
        }
        return nullptr;   // Nobody available
    }

    // ---- CLEAR: Delete every node and reset ----
    void clear() {
        DoctorNode* cur = head;
        while (cur != nullptr) {
            DoctorNode* next = cur->next;
            delete cur;
            cur = next;
        }
        head = tail = nullptr;
        count = 0;
    }

    // ---- TO ARRAY: Copy all doctors into a plain array ----
    int toArray(Doctor arr[], int maxCount) const {
        int n = 0;
        for (DoctorNode* cur = head; cur != nullptr && n < maxCount; cur = cur->next) {
            arr[n++] = cur->data;
        }
        return n;
    }

    // ---- FROM ARRAY: Load doctors from a plain array into this list ----
    void fromArray(const Doctor arr[], int count) {
        clear();
        for (int i = 0; i < count; i++) addDoctor(arr[i]);
    }

    int size() const { return count; }
};


// ============================================================
// GLOBAL VARIABLE
// g_tokenCounter is shared across the whole program.
// It starts at 999 so the first token issued is 1000.
// ============================================================
int g_tokenCounter = 999;


// ============================================================
// FORWARD DECLARATIONS — Patient, Search, and File functions
// (Full definitions appear further below)
// ============================================================
Patient  makeDefaultPatient();
bool     registerPatient(PriorityQueue& pq, RegularQueue& rq,
                         Patient patients[], int& patientCount);
bool     callNextPatient(PriorityQueue& pq, RegularQueue& rq,
                         Patient patients[], int patientCount,
                         Patient newHistory[], int& newHistoryCount,
                         DoctorList& doctors);
bool     cancelPatientToken(int token,
                            PriorityQueue& pq, RegularQueue& rq,
                            Patient patients[], int patientCount,
                            Patient newHistory[], int& newHistoryCount);
void     rebuildQueues(PriorityQueue& pq, RegularQueue& rq,
                       const Patient patients[], int patientCount);
Patient* findPatientByToken(Patient patients[], int patientCount, int token);

int  linearSearchByName(const Patient patients[], int patientCount,
                        const string& name,
                        Patient results[], int maxResults);
void insertionSortByToken(Patient patients[], int count);
bool binarySearchByToken(Patient patients[], int count, int token, Patient& out);

int  loadPatients(Patient arr[], int maxCount);
bool savePatients(const Patient patients[], int count);
int  loadDoctors(Doctor arr[], int maxCount);
bool saveDoctors(const Doctor doctors[], int count);
int  loadHistory(Patient arr[], int maxCount);
bool appendHistory(const Patient& patient);
int  loadTokenCounter();
bool saveTokenCounter(int token);
void ensureDataFiles();


// ============================================================
// UTILITY FUNCTIONS
// ============================================================

// Remove spaces and tabs from both ends of a string
string trim(const string& s) {
    int start = 0;
    while (start < (int)s.size() && (s[start] == ' ' || s[start] == '\t' || s[start] == '\r'))
        start++;

    int end = (int)s.size();
    while (end > start && (s[end-1] == ' ' || s[end-1] == '\t' || s[end-1] == '\r'))
        end--;

    return s.substr(start, end - start);
}

// Convert every letter in a string to lowercase
// We use the ASCII trick: adding 32 to an uppercase letter gives the lowercase version
string toLower(const string& s) {
    string result = s;
    for (int i = 0; i < (int)result.size(); i++) {
        if (result[i] >= 'A' && result[i] <= 'Z') result[i] += 32;
    }
    return result;
}

// A name is valid if it contains ONLY letters and spaces (no digits, no symbols)
bool isValidName(const string& name) {
    if (name.empty()) return false;
    for (int i = 0; i < (int)name.size(); i++) {
        if (!isalpha(name[i]) && name[i] != ' ') return false;
    }
    return true;
}

// Age must be 1–120
bool isValidAge(int age) {
    return age >= 1 && age <= 120;
}

// Contact must be at least 7 characters and contain only digits, +, -, spaces
bool isValidContact(const string& contact) {
    if (contact.empty()) return false;
    for (int i = 0; i < (int)contact.size(); i++) {
        char c = contact[i];
        if (!isdigit(c) && c != '-' && c != '+' && c != ' ') return false;
    }
    return (int)contact.size() >= 7;
}

// Department must exactly match one of the valid department names (case-insensitive)
bool isValidDepartment(const string& department) {
    for (int i = 0; i < MAX_DEPARTMENTS; i++) {
        if (toLower(DEPARTMENTS[i]) == toLower(department)) return true;
    }
    return false;
}

// Read an integer from the user that is between minVal and maxVal (inclusive).
// Keeps asking until the user enters something valid.
int readIntInRange(const string& prompt, int minVal, int maxVal) {
    string input;
    while (true) {
        cout << prompt;
        getline(cin, input);
        input = trim(input);

        try {
            int value = stoi(input);   // stoi = "string to integer"; throws if not a number
            if (value >= minVal && value <= maxVal) return value;
            showError("Please enter a number between " + to_string(minVal) +
                      " and " + to_string(maxVal) + ".");
        } catch (...) {
            // stoi threw an exception because the input was not a valid number
            showError("Invalid input. Please enter a whole number.");
        }
    }
}

// Read a valid name (letters and spaces only) from the user
string readName(const string& prompt) {
    string name;
    while (true) {
        getInput(prompt, name);
        if (isValidName(name)) return name;
        showError("Name must contain only letters and spaces — no digits or symbols.");
    }
}

// Read a valid contact number from the user
string readContact(const string& prompt) {
    string contact;
    while (true) {
        getInput(prompt, contact);
        if (isValidContact(contact)) return contact;
        showError("Invalid contact number. Must be at least 7 characters (digits, +, -, spaces).");
    }
}

// Read a valid department name from the user via a numbered menu
string readDepartment() {
    cout << "\n--- Select Department ---\n";
    for (int i = 0; i < MAX_DEPARTMENTS; i++) {
        cout << "[" << (i + 1) << "] " << DEPARTMENTS[i] << "\n";
    }
    int choice = readIntInRange("Choice: ", 1, MAX_DEPARTMENTS);
    return DEPARTMENTS[choice - 1];
}

// Return the current local time as a "HH:MM" string (24-hour)
string currentTimeHHMM() {
    time_t now        = time(nullptr);      // Seconds elapsed since 1 Jan 1970
    struct tm* local  = localtime(&now);    // Break into year/month/day/hour/min/sec
    char buf[6];
    strftime(buf, sizeof(buf), "%H:%M", local);   // Format: "14:30"
    return string(buf);
}

// Estimate how many minutes a patient has been waiting
int estimateWaitMinutes(const string& arrival) {
    int h1 = 0, m1 = 0, h2 = 0, m2 = 0;
    if (sscanf(arrival.c_str(), "%d:%d", &h1, &m1) != 2) return 0;

    string nowStr = currentTimeHHMM();
    if (sscanf(nowStr.c_str(), "%d:%d", &h2, &m2) != 2) return 0;

    int diff = (h2 * 60 + m2) - (h1 * 60 + m1);   // Convert to total minutes each, then subtract
    return diff < 0 ? 0 : diff;
}

// Ask a yes/no question; returns true if the user says "y" or "yes"
bool confirm(const string& prompt) {
    string input;
    while (true) {
        getInput(prompt + " (y/N): ", input);
        input = toLower(trim(input));
        if (input == "y" || input == "yes") return true;
        if (input.empty() || input == "n" || input == "no") return false;
        showError("Please enter y or n.");
    }
}


// ============================================================
// UI / DISPLAY FUNCTIONS
// ============================================================

// Convert our Color enum into the bit flags Windows needs for SetConsoleTextAttribute.
// Colours are created by combining RED, GREEN, BLUE flags (like mixing paint).
// The INTENSITY flag makes the colour brighter.
static WORD colorAttribute(Color c) {
    switch (c) {
        case RED:
            return FOREGROUND_RED | FOREGROUND_INTENSITY;
        case GREEN:
            return FOREGROUND_GREEN | FOREGROUND_INTENSITY;
        case YELLOW:
            // Yellow = Red + Green mixed together
            return FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_INTENSITY;
        case CYAN:
            // Cyan = Green + Blue mixed together
            return FOREGROUND_GREEN | FOREGROUND_BLUE | FOREGROUND_INTENSITY;
        case MAGENTA:
            // Magenta = Red + Blue mixed together
            return FOREGROUND_RED | FOREGROUND_BLUE | FOREGROUND_INTENSITY;
        case BRIGHT_WHITE:
            // Blue background + all foreground colours = bright white on blue
            return BACKGROUND_BLUE | FOREGROUND_RED | FOREGROUND_GREEN
                                   | FOREGROUND_BLUE | FOREGROUND_INTENSITY;
        case WHITE:
        default:
            return FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE;
    }
}

// Apply a colour to all text printed from this point on
void setColor(Color c) {
    SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), colorAttribute(c));
}

// Go back to normal white text
void resetColor() { setColor(WHITE); }

// Clear all text from the console screen
void clearScreen() {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

// Wait until the user presses Enter (so they can read the output before the menu reappears)
void pauseScreen() {
    cout << "\nPress Enter to continue...";
    cin.ignore(10000, '\n');
}

// Draw a decorative double-line box with a centred title
void drawBox(const string& title, int width) {
    setColor(MAGENTA);
    cout << "\xC9" << string(width - 2, '\xCD') << "\xBB\n";
    int pad = width - 2 - (int)title.size();
    cout << "\xBA" << string(pad / 2, ' ') << title << string(pad - pad / 2, ' ') << "\xBA\n";
    cout << "\xC8" << string(width - 2, '\xCD') << "\xBC\n";
    resetColor();
}

// Draw a simple horizontal divider line
void drawDivider(int width) {
    setColor(MAGENTA);
    cout << string(width, '\xCD') << endl;
    resetColor();
}

// Draw a section header in a single-line box (used for sub-headings)
void drawSectionHeader(const string& text) {
    const int width = 31;
    setColor(MAGENTA);
    cout << "\xDA" << string(width - 2, '\xC4') << "\xBF\n";
    cout << "\xB3  " << left << setw(width - 5) << text << "\xB3\n";
    cout << "\xC0" << string(width - 2, '\xC4') << "\xD9\n";
    resetColor();
}

// Draw one row in a table.
// cells[]  — array of strings, one per column
// widths[] — how wide each column should be (in characters)
// count    — number of columns
void drawTableRow(const string cells[], const int widths[], int count) {
    cout << "\xB3";   // Left vertical border
    for (int i = 0; i < count; i++) {
        // Print one space, then the cell text padded to widths[i]-1 chars, then the border
        cout << " " << left << setw(widths[i] - 1) << cells[i] << "\xB3";
    }
    cout << endl;
}

// Print the main menu in a decorative box
void showMainMenu() {
    setColor(MAGENTA);
    cout << "\xC9" << string(42, '\xCD') << "\xBB\n";
    cout << "\xBA   HOSPITAL TOKEN MANAGEMENT SYSTEM      \xBA\n";
    cout << "\xBA          Version 1.0  |  DSA Project     \xBA\n";
    cout << "\xCC" << string(42, '\xCD') << "\xB9\n";
    cout << "\xBA  [1]  Register New Patient               \xBA\n";
    cout << "\xBA  [2]  Call Next Patient                  \xBA\n";
    cout << "\xBA  [3]  Display Queue                      \xBA\n";
    cout << "\xBA  [4]  Search Patient                     \xBA\n";
    cout << "\xBA  [5]  Cancel Token                       \xBA\n";
    cout << "\xBA  [6]  Patient History                    \xBA\n";
    cout << "\xBA  [7]  Doctor Management                  \xBA\n";
    cout << "\xBA  [8]  Statistics Dashboard               \xBA\n";
    cout << "\xBA  [0]  Exit                               \xBA\n";
    cout << "\xC8" << string(42, '\xCD') << "\xBC\n";
    resetColor();
}

// Print a prompt in cyan, then read one line of user input
void getInput(const string& prompt, string& out) {
    setColor(CYAN);
    cout << prompt;
    resetColor();
    getline(cin, out);
    out = trim(out);
}

// Helper functions to print coloured status messages
void showSuccess(const string& msg) { setColor(GREEN);  cout << msg << endl; resetColor(); }
void showError  (const string& msg) { setColor(RED);    cout << msg << endl; resetColor(); }
void showWarning(const string& msg) { setColor(YELLOW); cout << msg << endl; resetColor(); }
void showInfo   (const string& msg) { setColor(WHITE);  cout << msg << endl; resetColor(); }

// Show an animated "loading" message (three dots appear one at a time)
void showLoading(const string& label) {
    setColor(CYAN);
    cout << label;
    for (int i = 0; i < 3; i++) { cout << "."; Sleep(180); }
    cout << endl;
    resetColor();
}

// Print all details of a single patient (a "card" view)
void showPatientCard(const Patient& p) {
    drawSectionHeader("Patient Details");
    cout << "Token   : " << p.tokenNumber    << "\n"
         << "Name    : " << p.name           << "\n"
         << "Age     : " << p.age            << "\n"
         << "Contact : " << p.contactNumber  << "\n"
         << "Type    : " << p.type           << "\n"
         << "Dept    : " << p.department     << "\n"
         << "Doctor  : " << p.assignedDoctor << "\n"
         << "Arrival : " << p.arrivalTime    << "\n"
         << "Status  : " << p.status         << endl;
}

// Print a big highlighted "NOW SERVING" banner for the next patient
void showNowServing(const Patient& p) {
    setColor(BRIGHT_WHITE);
    cout << "\xC9" << string(34, '\xCD') << "\xBB\n";
    cout << "\xBA         *  NOW SERVING  *        \xBA\n";
    cout << "\xBA   Token : " << left << setw(22) << p.tokenNumber                  << "\xBA\n";
    cout << "\xBA   Name  : " << left << setw(22) << p.name.substr(0, 22)           << "\xBA\n";
    cout << "\xBA   Dept  : " << left << setw(22) << p.department.substr(0, 22)     << "\xBA\n";
    cout << "\xBA   Doctor: " << left << setw(22) << p.assignedDoctor.substr(0, 22) << "\xBA\n";
    cout << "\xC8" << string(34, '\xCD') << "\xBC\n";
    resetColor();
}

// Print a list of patients as a formatted table with borders
void showPatientTable(const Patient patients[], int count) {
    // Column widths: Token(7), Name(17), Age(6), Department(15), Type(11), Status(10)
    int widths[] = {7, 17, 6, 15, 11, 10};

    // Top border
    cout << "\xDA" << string(6,  '\xC4') << "\xC2"
         << string(16, '\xC4') << "\xC2"
         << string(5,  '\xC4') << "\xC2"
         << string(14, '\xC4') << "\xC2"
         << string(10, '\xC4') << "\xC2"
         << string(9,  '\xC4') << "\xBF\n";

    // Header row
    string header[] = {"Token", "Name", "Age", "Department", "Type", "Status"};
    drawTableRow(header, widths, 6);

    // Separator line below header
    cout << "\xC3" << string(6,  '\xC4') << "\xC5"
         << string(16, '\xC4') << "\xC5"
         << string(5,  '\xC4') << "\xC5"
         << string(14, '\xC4') << "\xC5"
         << string(10, '\xC4') << "\xC5"
         << string(9,  '\xC4') << "\xB4\n";

    // One row per patient — red for Emergency, cyan for Regular
    for (int i = 0; i < count; i++) {
        const Patient& p = patients[i];
        setColor(p.type == "Emergency" ? RED : CYAN);

        string row[] = {
            to_string(p.tokenNumber),
            p.name.substr(0, 15),        // Truncate long names to fit the column
            to_string(p.age),
            p.department.substr(0, 13),
            p.type,
            p.status
        };
        drawTableRow(row, widths, 6);
        resetColor();
    }

    // Bottom border
    cout << "\xC0" << string(6,  '\xC4') << "\xC1"
         << string(16, '\xC4') << "\xC1"
         << string(5,  '\xC4') << "\xC1"
         << string(14, '\xC4') << "\xC1"
         << string(10, '\xC4') << "\xC1"
         << string(9,  '\xC4') << "\xD9\n";

    if (count == 0) showWarning("  (no records to display)");
}

// Print a list of doctors as a simple table
void showDoctorTable(const Doctor doctors[], int count) {
    int widths[] = {8, 18, 18, 15, 12};
    string header[] = {"ID", "Name", "Specialization", "Department", "Available"};
    drawTableRow(header, widths, 5);
    drawDivider(75);

    for (int i = 0; i < count; i++) {
        const Doctor& d = doctors[i];
        string row[] = {
            to_string(d.doctorID),
            d.name,
            d.specialization,
            d.department,
            d.isAvailable ? "Yes" : "No"
        };
        drawTableRow(row, widths, 5);
    }

    if (count == 0) showWarning("  (no doctors to display)");
}


// ============================================================
// PATIENT FUNCTIONS
// ============================================================

// Create and return a Patient filled with safe default values
Patient makeDefaultPatient() {
    Patient p;
    p.tokenNumber    = 0;
    p.name           = "";
    p.age            = 0;
    p.contactNumber  = "";
    p.type           = "Regular";
    p.department     = "";
    p.assignedDoctor = "Unassigned";
    p.arrivalTime    = "";
    p.status         = "Waiting";
    return p;
}

// Scan the patients array for a given token number.
// Returns a pointer to that Patient so the caller can modify it,
// or nullptr if the token is not found.
Patient* findPatientByToken(Patient patients[], int patientCount, int token) {
    for (int i = 0; i < patientCount; i++) {
        if (patients[i].tokenNumber == token) return &patients[i];
    }
    return nullptr;
}

// ---- REGISTER NEW PATIENT ----
// Collects patient details from the user, assigns a token number,
// and places the patient into the appropriate queue(s).
bool registerPatient(PriorityQueue& pq, RegularQueue& rq,
                     Patient patients[], int& patientCount) {
    // Safety check: make sure the array is not already full
    if (patientCount >= MAX_PATIENTS) {
        showError("Patient list is full. Cannot register more patients.");
        return false;
    }

    Patient p = makeDefaultPatient();

    // --- Gather information with validation ---
    p.name          = readName("Patient name: ");
    p.age           = readIntInRange("Age: ", 1, 120);
    p.contactNumber = readContact("Contact number: ");

    // Ask for patient type (loop until they enter "r" or "e")
    string typeInput;
    do {
        getInput("Type (R=Regular, E=Emergency): ", typeInput);
        typeInput = toLower(typeInput);
    } while (typeInput != "r" && typeInput != "e");
    p.type = (typeInput == "e") ? "Emergency" : "Regular";

    p.department  = readDepartment();

    // Auto-generate a unique token number by incrementing the global counter
    p.tokenNumber = ++g_tokenCounter;

    // Record what time this patient registered
    p.arrivalTime = currentTimeHHMM();

    // --- Store in the main array ---
    patients[patientCount++] = p;

    // --- Add to the priority queue (emergency patients jump ahead) ---
    pq.insert(p, p.type == "Emergency" ? 1 : 2);

    // --- Regular patients also go into the regular FIFO queue ---
    if (p.type == "Regular") rq.enqueue(p);

    showSuccess("Registered successfully. Token number: " + to_string(p.tokenNumber));
    return true;
}

// ---- CALL NEXT PATIENT ----
// Removes and serves the highest-priority patient from the queue.
// Only serves the patient if an available doctor exists in their department
// — otherwise they stay in the queue.
bool callNextPatient(PriorityQueue& pq, RegularQueue& rq,
                     Patient patients[], int patientCount,
                     Patient newHistory[], int& newHistoryCount,
                     DoctorList& doctors) {
    Patient served;

    // Peek at the top patient WITHOUT removing them yet
    if (!pq.peek(served)) {
        showWarning("No patients are currently waiting.");
        return false;
    }

    // Find their record in the main patients array
    Patient* stored = findPatientByToken(patients, patientCount, served.tokenNumber);

    // Check if an available doctor exists in this patient's department FIRST
    Doctor* doctor = nullptr;
    if (stored != nullptr) {
        doctor = doctors.findAvailableByDepartment(stored->department);
    }

    if (doctor == nullptr) {
        // No doctor available — do NOT serve the patient, keep them in queue
        showWarning("Cannot serve patient " + served.name + " (Token " +
                    to_string(served.tokenNumber) + ") - no available doctor in " +
                    (stored ? stored->department : served.department) + " department.");
        return false;
    }

    // Doctor IS available — now safely remove the patient from both queues
    pq.remove(served);
    if (served.type == "Regular") {
        Patient ignored;
        rq.removeByToken(served.tokenNumber, ignored);
    }

    // Update the record in the main patients array
    if (stored != nullptr) {
        stored->status = "Served";
        stored->assignedDoctor = doctor->name;
        served = *stored;

        // Mark the doctor as now busy
        doctor->isAvailable = false;
    }

    showNowServing(served);

    // Record this patient in the history
    newHistory[newHistoryCount++] = served;
    return true;
}

// ---- CANCEL A TOKEN ----
// Marks a waiting patient as cancelled and removes them from the queues.
bool cancelPatientToken(int token,
                        PriorityQueue& pq, RegularQueue& rq,
                        Patient patients[], int patientCount,
                        Patient newHistory[], int& newHistoryCount) {
    // Find the patient record in the main array
    Patient* stored = findPatientByToken(patients, patientCount, token);
    if (stored == nullptr) {
        showError("Token does not exist.");
        return false;
    }
    if (stored->status == "Cancelled") {
        showWarning("This token is already cancelled.");
        return false;
    }
    if (stored->status != "Waiting") {
        showWarning("Only tokens with 'Waiting' status can be cancelled.");
        return false;
    }

    // Remove from priority queue first
    Patient removed;
    if (!pq.removeByToken(token, removed)) {
        showError("Token is not in the waiting queue.");
        return false;
    }

    // Also remove from regular queue if applicable
    if (removed.type == "Regular") {
        Patient ignored;
        rq.removeByToken(token, ignored);
    }

    // Update status in the main array
    stored->status = "Cancelled";
    removed        = *stored;

    // Record in history
    newHistory[newHistoryCount++] = removed;

    showSuccess("Token " + to_string(token) + " has been cancelled.");
    return true;
}

// ---- REBUILD QUEUES ----
// Scans the patients array and re-inserts all "Waiting" patients into the queues.
// Called on startup (after loading from file) and after doctor-menu changes.
void rebuildQueues(PriorityQueue& pq, RegularQueue& rq,
                   const Patient patients[], int patientCount) {
    pq.clear();
    rq.clear();

    for (int i = 0; i < patientCount; i++) {
        if (patients[i].status == "Waiting") {
            pq.insert(patients[i], patients[i].type == "Emergency" ? 1 : 2);
            if (patients[i].type == "Regular") rq.enqueue(patients[i]);
        }
    }
}


// ============================================================
// SEARCH FUNCTIONS
// ============================================================

// ---- LINEAR SEARCH by name ----
// Checks EVERY patient one by one — simple but works on any order.
// Time complexity: O(n) — proportional to the number of patients.
// Returns the count of matches found; fills results[] with them.
int linearSearchByName(const Patient patients[], int patientCount,
                       const string& name,
                       Patient results[], int maxResults) {
    string query = toLower(trim(name));   // Normalise so "ali" finds "Ali"
    int found = 0;

    for (int i = 0; i < patientCount && found < maxResults; i++) {
        if (toLower(patients[i].name) == query) {
            results[found++] = patients[i];
        }
    }
    return found;
}

// ---- INSERTION SORT by token number ----
// Sorts the array so tokens go from smallest to largest.
// Must be done BEFORE binary search (which only works on sorted data).
//
// How it works: treat the first element as already sorted.
// For each subsequent element ("key"), shift larger elements
// one position right until we find where the key belongs.
// Time complexity: O(n²)
void insertionSortByToken(Patient patients[], int count) {
    for (int i = 1; i < count; i++) {
        Patient key = patients[i];   // The patient we are placing correctly
        int j = i - 1;

        // Shift everyone with a larger token number one position to the right
        while (j >= 0 && patients[j].tokenNumber > key.tokenNumber) {
            patients[j + 1] = patients[j];
            j--;
        }
        patients[j + 1] = key;   // Place the key in its correct sorted position
    }
}

// ---- BINARY SEARCH by token number ----
// Works by repeatedly halving the search space.
// REQUIRES the array to be sorted first — we sort it inside this function.
//
// IMPORTANT: Call this with a COPY of the patients array because
// insertionSortByToken will rearrange the elements.
// Time complexity: O(n log n) for sort + O(log n) for the search itself.
bool binarySearchByToken(Patient patients[], int count, int token, Patient& out) {
    insertionSortByToken(patients, count);   // Sort the copy first

    int low  = 0;
    int high = count - 1;

    while (low <= high) {
        // Pick the middle index (this formula avoids integer overflow)
        int mid = low + (high - low) / 2;

        if (patients[mid].tokenNumber == token) {
            out = patients[mid];
            return true;   // Found!
        } else if (patients[mid].tokenNumber < token) {
            low = mid + 1;    // Token must be in the RIGHT half
        } else {
            high = mid - 1;   // Token must be in the LEFT half
        }
    }
    return false;   // Not found
}


// ============================================================
// FILE I/O FUNCTIONS
// All data is stored in CSV (Comma-Separated Values) files.
// Each line in the file represents one record.
// ============================================================

// File names (stored in the same folder as the program)
// In TEST_MODE, use separate test files to avoid corrupting real data.
#if TEST_MODE
    static const char* PATIENTS_FILE = "test_patients.csv";
    static const char* DOCTORS_FILE  = "test_doctors.csv";
    static const char* HISTORY_FILE  = "test_history.csv";
    static const char* TOKEN_FILE    = "test_token_counter.txt";
#else
    static const char* PATIENTS_FILE = "patients.csv";
    static const char* DOCTORS_FILE  = "doctors.csv";
    static const char* HISTORY_FILE  = "history.csv";
    static const char* TOKEN_FILE    = "token_counter.txt";
#endif

// Split one CSV line into individual fields.
// Example: "1001,Ali,25,..." → cells[0]="1001", cells[1]="Ali", etc.
// Returns how many fields were found.
static int splitCsv(const string& line, string cells[], int maxCells) {
    int count = 0;
    stringstream ss(line);   // Wrap the string in a stream so we can read from it
    string cell;
    while (count < maxCells && getline(ss, cell, ',')) {   // Read up to the next comma
        cells[count++] = cell;
    }
    return count;
}

// Convert one Patient into a CSV line for saving to file
static string patientCsv(const Patient& p) {
    return to_string(p.tokenNumber) + "," +
           p.name            + "," +
           to_string(p.age)  + "," +
           p.contactNumber   + "," +
           p.type            + "," +
           p.department      + "," +
           p.assignedDoctor  + "," +
           p.arrivalTime     + "," +
           p.status;
}

// Create any data files that do not already exist
void ensureDataFiles() {
    const char* files[] = {PATIENTS_FILE, DOCTORS_FILE, HISTORY_FILE, TOKEN_FILE};
    for (int i = 0; i < 4; i++) {
        ifstream in(files[i]);
        if (!in.good()) {
            // File does not exist — create it
            ofstream out(files[i]);
            if (string(files[i]) == TOKEN_FILE) out << 999;   // Default starting token
        }
    }
}

// Load patients from the CSV file into arr[].
// Returns how many patients were loaded.
int loadPatients(Patient arr[], int maxCount) {
    ensureDataFiles();
    showLoading("Loading patients");
    int count = 0;
    ifstream file(PATIENTS_FILE);
    string line;

    while (count < maxCount && getline(file, line)) {
        if (line.empty()) continue;

        string c[9];   // A patient has 9 fields
        if (splitCsv(line, c, 9) != 9) {
            showWarning("Skipped a malformed patient row (wrong number of fields).");
            continue;
        }

        Patient p;
        p.tokenNumber    = atoi(c[0].c_str());   // atoi converts "1001" → 1001
        p.name           = c[1];
        p.age            = atoi(c[2].c_str());
        p.contactNumber  = c[3];
        p.type           = c[4];
        p.department     = c[5];
        p.assignedDoctor = c[6];
        p.arrivalTime    = c[7];
        p.status         = c[8];
        arr[count++]     = p;
    }
    return count;
}

// Save all patients to the CSV file (overwrites the existing file completely)
bool savePatients(const Patient patients[], int count) {
    showLoading("Saving patients");
    ofstream file(PATIENTS_FILE, ios::trunc);   // trunc = clear file before writing
    if (!file) return false;

    for (int i = 0; i < count; i++) {
        file << patientCsv(patients[i]) << "\n";
    }
    return true;
}

// Load doctors from the CSV file into arr[].
int loadDoctors(Doctor arr[], int maxCount) {
    ensureDataFiles();
    showLoading("Loading doctors");
    int count = 0;
    ifstream file(DOCTORS_FILE);
    string line;

    while (count < maxCount && getline(file, line)) {
        if (line.empty()) continue;

        string c[5];   // A doctor has 5 fields
        if (splitCsv(line, c, 5) != 5) {
            showWarning("Skipped a malformed doctor row.");
            continue;
        }

        Doctor d;
        d.doctorID       = atoi(c[0].c_str());
        d.name           = c[1];
        d.specialization = c[2];
        d.department     = c[3];
        d.isAvailable    = (c[4] == "1");   // "1" → true, anything else → false
        arr[count++]     = d;
    }
    return count;
}

// Save all doctors to the CSV file
bool saveDoctors(const Doctor doctors[], int count) {
    showLoading("Saving doctors");
    ofstream file(DOCTORS_FILE, ios::trunc);
    if (!file) return false;

    for (int i = 0; i < count; i++) {
        const Doctor& d = doctors[i];
        file << d.doctorID << ","
             << d.name << ","
             << d.specialization << ","
             << d.department << ","
             << (d.isAvailable ? 1 : 0) << "\n";
    }
    return true;
}

// Load history records from the CSV file into arr[].
int loadHistory(Patient arr[], int maxCount) {
    ensureDataFiles();
    showLoading("Loading history");
    int count = 0;
    ifstream file(HISTORY_FILE);
    string line;

    while (count < maxCount && getline(file, line)) {
        if (line.empty()) continue;

        string c[9];
        if (splitCsv(line, c, 9) != 9) {
            showWarning("Skipped a malformed history row.");
            continue;
        }

        Patient p;
        p.tokenNumber    = atoi(c[0].c_str());
        p.name           = c[1];
        p.age            = atoi(c[2].c_str());
        p.contactNumber  = c[3];
        p.type           = c[4];
        p.department     = c[5];
        p.assignedDoctor = c[6];
        p.arrivalTime    = c[7];
        p.status         = c[8];
        arr[count++]     = p;
    }
    return count;
}

// Append ONE patient to the history file WITHOUT overwriting existing records.
// ios::app = "append mode" — adds to the end of the file.
bool appendHistory(const Patient& patient) {
    ofstream file(HISTORY_FILE, ios::app);
    if (!file) return false;
    file << patientCsv(patient) << "\n";
    return true;
}

// Read the saved token counter from file (so tokens don't repeat after restart)
int loadTokenCounter() {
    ensureDataFiles();
    ifstream file(TOKEN_FILE);
    int token = 999;
    file >> token;
    return (token < 999) ? 999 : token;   // Never go below 999
}

// Write the current token counter to file
bool saveTokenCounter(int token) {
    ofstream file(TOKEN_FILE, ios::trunc);
    if (!file) return false;
    file << token;
    return true;
}


// ============================================================
// MENU HELPER FUNCTIONS
// These handle each numbered menu option.
// ============================================================

// Show the current queue split into Emergency and Regular sections
static void displayQueueView(const PriorityQueue& queue) {
    // Get all waiting patients from the priority queue into a flat array
    Patient all[MAX_PATIENTS];
    int allCount = queue.toArray(all, MAX_PATIENTS);

    // Split into emergency and regular
    Patient emergency[MAX_PATIENTS];
    int emergencyCount = 0;
    Patient regular[MAX_PATIENTS];
    int regularCount = 0;

    for (int i = 0; i < allCount; i++) {
        if (all[i].type == "Emergency") emergency[emergencyCount++] = all[i];
        else                            regular[regularCount++]     = all[i];
    }

    drawSectionHeader("Emergency Queue");
    showPatientTable(emergency, emergencyCount);
    drawSectionHeader("Regular Queue");
    showPatientTable(regular, regularCount);
}

// Search sub-menu: find a patient by token (Binary Search) or by name (Linear Search)
static void searchMenu(const Patient patients[], int patientCount) {
    drawSectionHeader("Search Patient");
    showInfo("[1] Search by token number  (Binary Search)");
    showInfo("[2] Search by name          (Linear Search)");

    int choice = readIntInRange("Choice: ", 1, 2);

    if (choice == 1) {
        int token = readIntInRange("Token number: ", 1, 999999);

        // Binary search requires a sorted array, so we sort a COPY to avoid
        // changing the order of the original patients array.
        Patient copy[MAX_PATIENTS];
        for (int i = 0; i < patientCount; i++) copy[i] = patients[i];

        Patient found;
        if (binarySearchByToken(copy, patientCount, token, found)) {
            showPatientCard(found);
        } else {
            showWarning("Patient with that token number was not found.");
        }

    } else {
        string name = readName("Patient name: ");

        Patient results[MAX_PATIENTS];
        int resultCount = linearSearchByName(patients, patientCount, name, results, MAX_PATIENTS);

        if (resultCount == 0) showWarning("No patient with that name was found.");
        else                  showPatientTable(results, resultCount);
    }
}

// History sub-menu: view, peek, filter, or clear the history stack
static void historyMenu(HistoryStack& historyStack) {
    drawSectionHeader("Patient History");
    showInfo("[1] View all history");
    showInfo("[2] Peek - see the most recently added record");
    showInfo("[3] Clear history (in-memory only, file unchanged)");
    showInfo("[4] Filter by status");

    int choice = readIntInRange("Choice: ", 1, 4);

    if (choice == 1) {
        historyStack.display();

    } else if (choice == 2) {
        Patient p;
        if (historyStack.peek(p)) showPatientCard(p);
        else                      showWarning("History is empty.");

    } else if (choice == 3) {
        if (confirm("Clear in-memory history")) {
            historyStack.clear();
            showSuccess("History cleared in memory.");
        }

    } else {
        showInfo("[1] Served");
        showInfo("[2] Cancelled");
        int status = readIntInRange("Choice: ", 1, 2);
        historyStack.displayByStatus(status == 1 ? "Served" : "Cancelled");
    }
}

// Manually assign an available doctor to a waiting patient
static bool assignDoctor(DoctorList& doctors, Patient patients[], int patientCount) {
    int token = readIntInRange("Patient token: ", 1, 999999);

    Patient* patient = findPatientByToken(patients, patientCount, token);
    if (patient == nullptr || patient->status != "Waiting") {
        showError("No waiting patient with that token was found.");
        return false;
    }

    Doctor* doctor = doctors.findAvailableByDepartment(patient->department);
    if (doctor == nullptr) {
        showWarning("No available doctor in the " + patient->department + " department.");
        return false;
    }

    patient->assignedDoctor = doctor->name;
    doctor->isAvailable     = false;   // Doctor is now busy

    showSuccess("Assigned Dr. " + doctor->name + " to token " + to_string(token));
    return true;
}

// Doctor management sub-menu
static void doctorMenu(DoctorList& doctors, Patient patients[], int patientCount) {
    drawSectionHeader("Doctor Management");
    showInfo("[1] Add new doctor");
    showInfo("[2] View all doctors");
    showInfo("[3] Toggle doctor availability (Available <-> Busy)");
    showInfo("[4] Manually assign doctor to a patient");
    showInfo("[5] View doctors by department");

    int choice = readIntInRange("Choice: ", 1, 5);

    if (choice == 1) {
        Doctor d;
        d.doctorID       = readIntInRange("Doctor ID: ", 1, 999999);
        d.name           = readName("Doctor name: ");
        getInput("Specialization: ", d.specialization);
        d.department     = readDepartment();
        d.isAvailable    = true;   // New doctors start as available

        if (doctors.addDoctor(d)) showSuccess("Doctor added successfully.");
        else                      showError("A doctor with that ID already exists.");

    } else if (choice == 2) {
        doctors.displayAll();

    } else if (choice == 3) {
        int id = readIntInRange("Doctor ID: ", 1, 999999);
        if (doctors.toggleAvailability(id)) showSuccess("Availability updated.");
        else                                showError("Doctor not found.");

    } else if (choice == 4) {
        assignDoctor(doctors, patients, patientCount);

    } else {
        string dept = readDepartment();
        doctors.displayByDepartment(dept);
    }
}

// Statistics dashboard
static void showStatistics(const PriorityQueue& queue,
                            const Patient patients[], int patientCount) {
    int served    = 0;
    int cancelled = 0;
    int waitSum   = 0;   // Sum of wait times for currently waiting patients

    for (int i = 0; i < patientCount; i++) {
        if (patients[i].status == "Served")    served++;
        if (patients[i].status == "Cancelled") cancelled++;
        if (patients[i].status == "Waiting")   waitSum += estimateWaitMinutes(patients[i].arrivalTime);
    }

    int waiting = queue.size();   // Total patients currently in queue

    drawSectionHeader("Statistics Dashboard");
    showInfo("Total registered today       : " + to_string(patientCount));
    showInfo("Currently waiting (Regular)  : " + to_string(queue.countByType("Regular")));
    showInfo("Currently waiting (Emergency): " + to_string(queue.countByType("Emergency")));
    showInfo("Total served today           : " + to_string(served));
    showInfo("Total cancelled              : " + to_string(cancelled));
    showInfo("Average wait time (waiting)  : " +
             to_string(waiting == 0 ? 0 : waitSum / waiting) + " minutes");
}


// ============================================================
// MAIN — Program Entry Point
// ============================================================
#if !TEST_MODE
int main() {
    // ---- Step 1: Initialise all data ----

    ensureDataFiles();                       // Create CSV files if they don't exist
    g_tokenCounter = loadTokenCounter();     // Restore the last-used token number

    // Declare all our data arrays (on the stack)
    Patient patients[MAX_PATIENTS];
    int     patientCount = 0;

    Patient historyRecords[MAX_HISTORY];
    int     historyRecordCount = 0;

    // Temp arrays used when saving doctors to file
    Doctor  doctorArr[MAX_DOCTORS];
    int     doctorArrCount = 0;

    // Load all saved data from files
    patientCount       = loadPatients(patients,       MAX_PATIENTS);
    historyRecordCount = loadHistory(historyRecords,  MAX_HISTORY);
    doctorArrCount     = loadDoctors(doctorArr,       MAX_DOCTORS);

    // ---- Step 2: Set up data structures ----

    DoctorList    doctors;
    PriorityQueue priorityQueue;
    RegularQueue  regularQueue;
    HistoryStack  historyStack;

    // Populate doctor linked list from the loaded array
    doctors.fromArray(doctorArr, doctorArrCount);

    // Re-insert all "Waiting" patients back into the queues
    rebuildQueues(priorityQueue, regularQueue, patients, patientCount);

    // Push all history records onto the history stack
    for (int i = 0; i < historyRecordCount; i++) {
        historyStack.push(historyRecords[i]);
    }

    // ---- Step 3: Main Menu Loop ----

    bool running = true;
    while (running) {
        clearScreen();
        showMainMenu();
        int choice = readIntInRange("Enter choice: ", 0, 8);
        clearScreen();

        // Small temporary array to collect history entries made by each action
        Patient newHistory[10];
        int     newHistoryCount = 0;

        if (choice == 1) {
            // ---- Register New Patient ----
            if (registerPatient(priorityQueue, regularQueue, patients, patientCount)) {
                savePatients(patients, patientCount);
                saveTokenCounter(g_tokenCounter);
            }

        } else if (choice == 2) {
            // ---- Call Next Patient ----
            if (callNextPatient(priorityQueue, regularQueue,
                                patients, patientCount,
                                newHistory, newHistoryCount,
                                doctors)) {
                for (int i = 0; i < newHistoryCount; i++) {
                    historyStack.push(newHistory[i]);
                    appendHistory(newHistory[i]);
                }
                savePatients(patients, patientCount);
                doctorArrCount = doctors.toArray(doctorArr, MAX_DOCTORS);
                saveDoctors(doctorArr, doctorArrCount);
            }

        } else if (choice == 3) {
            // ---- Display Queue ----
            displayQueueView(priorityQueue);

        } else if (choice == 4) {
            // ---- Search Patient ----
            searchMenu(patients, patientCount);

        } else if (choice == 5) {
            // ---- Cancel Token ----
            int token = readIntInRange("Token to cancel: ", 1, 999999);
            if (cancelPatientToken(token, priorityQueue, regularQueue,
                                   patients, patientCount,
                                   newHistory, newHistoryCount)) {
                for (int i = 0; i < newHistoryCount; i++) {
                    historyStack.push(newHistory[i]);
                    appendHistory(newHistory[i]);
                }
                savePatients(patients, patientCount);
            }

        } else if (choice == 6) {
            // ---- Patient History ----
            historyMenu(historyStack);

        } else if (choice == 7) {
            // ---- Doctor Management ----
            doctorMenu(doctors, patients, patientCount);
            // Save any changes made to doctors or patient assignments
            doctorArrCount = doctors.toArray(doctorArr, MAX_DOCTORS);
            saveDoctors(doctorArr, doctorArrCount);
            savePatients(patients, patientCount);
            // Rebuild queues in case patient assignments changed
            rebuildQueues(priorityQueue, regularQueue, patients, patientCount);

        } else if (choice == 8) {
            // ---- Statistics Dashboard ----
            showStatistics(priorityQueue, patients, patientCount);

        } else {
            // ---- Exit (choice == 0) ----
            running = false;
        }

        if (running) pauseScreen();
    }

    // ---- Step 4: Save everything before closing ----
    doctorArrCount = doctors.toArray(doctorArr, MAX_DOCTORS);
    saveDoctors(doctorArr, doctorArrCount);
    savePatients(patients, patientCount);
    saveTokenCounter(g_tokenCounter);

    showSuccess("Goodbye. All data has been saved.");
    return 0;
}
#endif
