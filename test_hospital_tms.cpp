// ============================================================
// COMPREHENSIVE TEST SUITE — Hospital Token Management System
// ============================================================
// Tests every function/method with 30+ patients, 30+ doctors,
// all 6 departments, Regular & Emergency, every class method
// exercised like a real user would use them.
//
// Compile: g++ -o test_hospital test_hospital_tms.cpp -std=c++11
// Run:     ./test_hospital
// ============================================================

#define TEST_MODE 1

// 1 = delete test files after run, 0 = keep for inspection
const int DELETE_TEST_FILES = 1;
#include "hospital_tms.cpp"

#include <cstdio>
#include <cassert>
using namespace std;

// ============================================================
// GLOBALS
// ============================================================
int testsPassed = 0;
int testsFailed = 0;

#define TEST(name) do { cout << "  Testing " << name << "... "; } while(0)
#define PASS() do { cout << "PASSED\n"; testsPassed++; } while(0)
#define FAIL(msg) do { cout << "FAILED: " << msg << "\n"; testsFailed++; } while(0)
#define CHECK(cond) do { if (!(cond)) { FAIL(#cond); return; } } while(0)

Patient makePatient(int t, const string& n, int a, const string& c,
                    const string& ty, const string& d, const string& dr,
                    const string& tm, const string& s) {
    Patient p; p.tokenNumber=t; p.name=n; p.age=a; p.contactNumber=c;
    p.type=ty; p.department=d; p.assignedDoctor=dr; p.arrivalTime=tm; p.status=s; return p;
}

Patient makePA(int t, const string& n, int a, const string& ty, const string& d) {
    return makePatient(t, n, a, "0300-1234567", ty, d, "Unassigned", "09:00", "Waiting");
}

Doctor makeDoc(int id, const string& n, const string& spec,
               const string& dept, bool avail) {
    Doctor d; d.doctorID=id; d.name=n; d.specialization=spec; d.department=dept; d.isAvailable=avail; return d;
}

// ============================================================
// SECTION 1: UTILITY FUNCTION TESTS
// ============================================================
void test_trim() {
    TEST("trim");
    CHECK(trim("  hello  ") == "hello");      // leading/trailing spaces
    CHECK(trim("hello") == "hello");           // no trim needed
    CHECK(trim("  ") == "");                   // only spaces
    CHECK(trim("") == "");                     // empty
    CHECK(trim("\t\r") == "");                 // tabs and carriage returns
    CHECK(trim("  a b c  ") == "a b c");       // internal spaces preserved
    CHECK(trim("x") == "x");                   // single char
    CHECK(trim("  x") == "x");                 // single char with leading
    CHECK(trim("\t\thello\t\r") == "hello");   // mixed whitespace
    PASS();
}

void test_toLower() {
    TEST("toLower");
    CHECK(toLower("Hello World") == "hello world");  // mixed case
    CHECK(toLower("ABC") == "abc");                   // all upper
    CHECK(toLower("abc") == "abc");                   // all lower
    CHECK(toLower("123!@#") == "123!@#");             // non-alpha unchanged
    CHECK(toLower("") == "");                          // empty
    CHECK(toLower("A1B2C3") == "a1b2c3");             // alphanumeric
    CHECK(toLower("XYZ") == "xyz");                   // edge of alphabet
    PASS();
}

void test_isValidName() {
    TEST("isValidName");
    CHECK(isValidName("John") == true);          // simple name
    CHECK(isValidName("John Doe") == true);      // with space
    CHECK(isValidName("Alice-Bob") == false);    // hyphen not allowed
    CHECK(isValidName("") == false);             // empty
    CHECK(isValidName("John123") == false);      // digits
    CHECK(isValidName("John@Doe") == false);     // symbols
    CHECK(isValidName("A") == true);             // single letter
    CHECK(isValidName("   ") == true);           // only spaces (spaces are valid chars)
    CHECK(isValidName("Mohammad Ali Khan") == true); // multiple spaces
    PASS();
}

void test_isValidAge() {
    TEST("isValidAge");
    CHECK(isValidAge(1) == true);      // minimum
    CHECK(isValidAge(120) == true);    // maximum
    CHECK(isValidAge(30) == true);     // typical
    CHECK(isValidAge(0) == false);     // below min
    CHECK(isValidAge(121) == false);   // above max
    CHECK(isValidAge(-5) == false);    // negative
    CHECK(isValidAge(50) == true);     // typical adult
    CHECK(isValidAge(18) == true);     // teenager
    PASS();
}

void test_isValidContact() {
    TEST("isValidContact");
    CHECK(isValidContact("03001234567") == true);        // standard mobile
    CHECK(isValidContact("+92-300-1234567") == true);   // with + and -
    CHECK(isValidContact("123 456 7890") == true);       // with spaces
    CHECK(isValidContact("") == false);                   // empty
    CHECK(isValidContact("123") == false);                // too short
    CHECK(isValidContact("abc1234567") == false);         // letters
    CHECK(isValidContact("0300-1234567") == true);        // hyphenated
    CHECK(isValidContact("+1 (555) 123-4567") == false); // parentheses not allowed
    PASS();
}

void test_isValidDepartment() {
    TEST("isValidDepartment");
    CHECK(isValidDepartment("Cardiology") == true);     // exact match
    CHECK(isValidDepartment("cardiology") == true);     // case insensitive
    CHECK(isValidDepartment("CARDIOLOGY") == true);     // all caps
    CHECK(isValidDepartment("Neurology") == true);      // second dept
    CHECK(isValidDepartment("Orthopedics") == true);    // third
    CHECK(isValidDepartment("Pediatrics") == true);     // fourth
    CHECK(isValidDepartment("Emergency") == true);      // fifth
    CHECK(isValidDepartment("General") == true);        // sixth
    CHECK(isValidDepartment("Dermatology") == false);   // not valid
    CHECK(isValidDepartment("") == false);               // empty
    CHECK(isValidDepartment("NEUROLOGY") == true);      // all caps variant
    PASS();
}

void test_currentTimeHHMM() {
    TEST("currentTimeHHMM");
    string t = currentTimeHHMM();
    CHECK(t.size() == 5);          // HH:MM = 5 chars
    CHECK(t[2] == ':');            // colon at position 2
    int h = stoi(t.substr(0, 2));  // hours 0-23
    CHECK(h >= 0 && h <= 23);
    int m = stoi(t.substr(3, 2));  // minutes 0-59
    CHECK(m >= 0 && m <= 59);
    // Test that calling twice gives the same format
    string t2 = currentTimeHHMM();
    CHECK(t2.size() == 5);
    PASS();
}

void test_estimateWaitMinutes() {
    TEST("estimateWaitMinutes");
    // Invalid inputs return 0
    CHECK(estimateWaitMinutes("") == 0);
    CHECK(estimateWaitMinutes("abc") == 0);
    CHECK(estimateWaitMinutes("not-a-time") == 0);
    // Future time should give 0 (or non-negative)
    int wait = estimateWaitMinutes("23:59");
    CHECK(wait >= 0);
    PASS();
}

void test_makeDefaultPatient() {
    TEST("makeDefaultPatient");
    Patient p = makeDefaultPatient();
    CHECK(p.tokenNumber == 0);
    CHECK(p.name == "");
    CHECK(p.age == 0);
    CHECK(p.contactNumber == "");
    CHECK(p.type == "Regular");
    CHECK(p.department == "");
    CHECK(p.assignedDoctor == "Unassigned");
    CHECK(p.arrivalTime == "");
    CHECK(p.status == "Waiting");
    PASS();
}

// ============================================================
// SECTION 2: RegularQueue — test every method
// ============================================================
void test_RegularQueue_AllMethods() {
    cout << "\n=== RegularQueue: All Methods ===\n";

    // --- Constructor + isEmpty + size on empty ---
    { RegularQueue q;
      TEST("constructor + isEmpty(true) + size(0)");
      CHECK(q.isEmpty() == true); CHECK(q.size() == 0);
      Patient p; CHECK(q.dequeue(p) == false); CHECK(q.peek(p) == false); PASS(); }

    // --- enqueue + size + isEmpty(false) ---
    { RegularQueue q;
      q.enqueue(makePA(1001,"Alice",30,"Regular","Cardiology"));
      TEST("enqueue + size(1) + isEmpty(false)");
      CHECK(q.isEmpty() == false); CHECK(q.size() == 1); PASS(); }

    // --- enqueue multiple + peek(FIFO) ---
    { RegularQueue q;
      q.enqueue(makePA(1001,"First",30,"Regular","Cardiology"));
      q.enqueue(makePA(1002,"Second",40,"Regular","Neurology"));
      q.enqueue(makePA(1003,"Third",25,"Regular","Orthopedics"));
      Patient f;
      TEST("peek shows front without removing");
      CHECK(q.peek(f) == true); CHECK(f.tokenNumber == 1001); CHECK(q.size() == 3); PASS(); }

    // --- dequeue FIFO order ---
    { RegularQueue q;
      q.enqueue(makePA(1001,"A",30,"Regular","Cardiology"));
      q.enqueue(makePA(1002,"B",40,"Regular","Neurology"));
      q.enqueue(makePA(1003,"C",25,"Regular","Orthopedics"));
      Patient out;
      TEST("dequeue FIFO: A->B->C");
      CHECK(q.dequeue(out)==true && out.tokenNumber==1001);
      CHECK(q.dequeue(out)==true && out.tokenNumber==1002);
      CHECK(q.dequeue(out)==true && out.tokenNumber==1003);
      CHECK(q.isEmpty()==true); PASS(); }

    // --- dequeue on empty returns false ---
    { RegularQueue q; Patient p;
      TEST("dequeue on empty returns false");
      CHECK(q.dequeue(p) == false); PASS(); }

    // --- removeByToken front ---
    { RegularQueue q;
      q.enqueue(makePA(1001,"A",30,"Regular","Cardiology"));
      q.enqueue(makePA(1002,"B",40,"Regular","Neurology"));
      Patient out;
      TEST("removeByToken from front");
      CHECK(q.removeByToken(1001,out)==true && out.tokenNumber==1001);
      CHECK(q.size()==1); PASS(); }

    // --- removeByToken rear ---
    { RegularQueue q;
      q.enqueue(makePA(1001,"A",30,"Regular","Cardiology"));
      q.enqueue(makePA(1002,"B",40,"Regular","Neurology"));
      Patient out;
      TEST("removeByToken from rear");
      CHECK(q.removeByToken(1002,out)==true && out.tokenNumber==1002);
      CHECK(q.size()==1); PASS(); }

    // --- removeByToken middle ---
    { RegularQueue q;
      q.enqueue(makePA(1001,"A",30,"Regular","Cardiology"));
      q.enqueue(makePA(1002,"B",40,"Regular","Neurology"));
      q.enqueue(makePA(1003,"C",25,"Regular","Orthopedics"));
      Patient out;
      TEST("removeByToken from middle + remaining order");
      CHECK(q.removeByToken(1002,out)==true && out.tokenNumber==1002);
      CHECK(q.dequeue(out)==true && out.tokenNumber==1001);
      CHECK(q.dequeue(out)==true && out.tokenNumber==1003);
      CHECK(q.isEmpty()==true); PASS(); }

    // --- removeByToken not found ---
    { RegularQueue q;
      q.enqueue(makePA(1001,"A",30,"Regular","Cardiology"));
      Patient out;
      TEST("removeByToken not found returns false");
      CHECK(q.removeByToken(9999,out)==false); CHECK(q.size()==1); PASS(); }

    // --- clear ---
    { RegularQueue q;
      for(int i=0;i<10;i++) q.enqueue(makePA(2000+i,"P",30,"Regular","General"));
      TEST("clear empties queue");
      CHECK(q.size()==10); q.clear(); CHECK(q.isEmpty()==true); CHECK(q.size()==0); PASS(); }

    // --- toArray ---
    { RegularQueue q;
      q.enqueue(makePA(1001,"A",30,"Regular","Cardiology"));
      q.enqueue(makePA(1002,"B",40,"Regular","Neurology"));
      Patient arr[10]; int n = q.toArray(arr,10);
      TEST("toArray returns correct order and count");
      CHECK(n==2); CHECK(arr[0].tokenNumber==1001); CHECK(arr[1].tokenNumber==1002); PASS(); }

    // --- toArray with maxCount smaller ---
    { RegularQueue q;
      q.enqueue(makePA(1001,"A",30,"Regular","Cardiology"));
      q.enqueue(makePA(1002,"B",40,"Regular","Neurology"));
      q.enqueue(makePA(1003,"C",25,"Regular","Orthopedics"));
      Patient arr[2]; int n = q.toArray(arr,2);
      TEST("toArray respects maxCount limit");
      CHECK(n==2); CHECK(arr[0].tokenNumber==1001); CHECK(arr[1].tokenNumber==1002); PASS(); }

    // --- enqueue after dequeue (reuse) ---
    { RegularQueue q;
      q.enqueue(makePA(1001,"A",30,"Regular","Cardiology"));
      Patient out; q.dequeue(out);
      q.enqueue(makePA(2001,"B",40,"Regular","Neurology"));
      TEST("enqueue after dequeue still works");
      CHECK(q.size()==1); CHECK(q.peek(out)==true && out.tokenNumber==2001); PASS(); }

    // --- many enqueue/dequeue cycles ---
    { RegularQueue q;
      for(int i=0;i<5;i++) q.enqueue(makePA(3000+i,"P",30,"Regular","General"));
      Patient out;
      for(int i=0;i<5;i++) { q.dequeue(out); CHECK(out.tokenNumber==3000+i); }
      TEST("FIFO holds across 5 enqueue/dequeue cycles");
      CHECK(q.isEmpty()==true); PASS(); }
}

// ============================================================
// SECTION 3: PriorityQueue — test every method
// ============================================================
void test_PriorityQueue_AllMethods() {
    cout << "\n=== PriorityQueue: All Methods ===\n";

    // --- Constructor + isEmpty + size ---
    { PriorityQueue pq;
      TEST("constructor + isEmpty(true) + size(0)");
      CHECK(pq.isEmpty()==true); CHECK(pq.size()==0);
      Patient p; CHECK(pq.remove(p)==false); CHECK(pq.peek(p)==false); PASS(); }

    // --- insert single + peek + size ---
    { PriorityQueue pq;
      pq.insert(makePA(1001,"A",30,"Regular","Cardiology"),2);
      TEST("insert one + size(1)");
      CHECK(pq.size()==1); Patient o; CHECK(pq.peek(o)==true && o.tokenNumber==1001); PASS(); }

    // --- Emergency(1) before Regular(2) ---
    { PriorityQueue pq;
      pq.insert(makePA(1001,"Reg",30,"Regular","Cardiology"),2);
      pq.insert(makePA(1002,"Emg",45,"Emergency","Emergency"),1);
      TEST("Emergency before Regular");
      Patient o; pq.remove(o); CHECK(o.tokenNumber==1002);
      pq.remove(o); CHECK(o.tokenNumber==1001); PASS(); }

    // --- All E before all R ---
    { PriorityQueue pq;
      pq.insert(makePA(1001,"R1",30,"Regular","General"),2);
      pq.insert(makePA(1002,"E1",45,"Emergency","Emergency"),1);
      pq.insert(makePA(1003,"R2",25,"Regular","Cardiology"),2);
      pq.insert(makePA(1004,"E2",50,"Emergency","Emergency"),1);
      TEST("all E before all R with 4 patients");
      Patient o;
      CHECK(pq.remove(o)==true && o.type=="Emergency");
      CHECK(pq.remove(o)==true && o.type=="Emergency");
      CHECK(pq.remove(o)==true && o.type=="Regular");
      CHECK(pq.remove(o)==true && o.type=="Regular");
      CHECK(pq.isEmpty()==true); PASS(); }

    // --- FIFO among same priority ---
    { PriorityQueue pq;
      pq.insert(makePA(1001,"First",30,"Regular","General"),2);
      pq.insert(makePA(1002,"Second",40,"Regular","Cardiology"),2);
      pq.insert(makePA(1003,"Third",25,"Regular","Neurology"),2);
      TEST("FIFO among same priority");
      Patient o;
      CHECK(pq.remove(o)==true && o.tokenNumber==1001);
      CHECK(pq.remove(o)==true && o.tokenNumber==1002);
      CHECK(pq.remove(o)==true && o.tokenNumber==1003); PASS(); }

    // --- removeByToken from head ---
    { PriorityQueue pq;
      pq.insert(makePA(1001,"E1",30,"Emergency","Emergency"),1);
      pq.insert(makePA(1002,"R1",40,"Regular","General"),2);
      Patient o;
      TEST("removeByToken from head");
      CHECK(pq.removeByToken(1001,o)==true && o.tokenNumber==1001); CHECK(pq.size()==1); PASS(); }

    // --- removeByToken from tail ---
    { PriorityQueue pq;
      pq.insert(makePA(1001,"E1",30,"Emergency","Emergency"),1);
      pq.insert(makePA(1002,"R1",40,"Regular","General"),2);
      Patient o;
      TEST("removeByToken from tail");
      CHECK(pq.removeByToken(1002,o)==true && o.tokenNumber==1002); CHECK(pq.size()==1); PASS(); }

    // --- removeByToken from middle of 3 ---
    { PriorityQueue pq;
      pq.insert(makePA(1001,"E1",30,"Emergency","Emergency"),1);
      pq.insert(makePA(1002,"E2",35,"Emergency","Emergency"),1);
      pq.insert(makePA(1003,"R1",40,"Regular","General"),2);
      Patient o;
      TEST("removeByToken from middle");
      CHECK(pq.removeByToken(1002,o)==true && o.tokenNumber==1002);
      CHECK(pq.size()==2);
      // remaining: 1001(E), 1003(R)
      CHECK(pq.remove(o)==true && o.tokenNumber==1001);
      CHECK(pq.remove(o)==true && o.tokenNumber==1003); PASS(); }

    // --- removeByToken not found ---
    { PriorityQueue pq;
      pq.insert(makePA(1001,"A",30,"Regular","Cardiology"),2);
      Patient o;
      TEST("removeByToken not found");
      CHECK(pq.removeByToken(9999,o)==false); CHECK(pq.size()==1); PASS(); }

    // --- countByType ---
    { PriorityQueue pq;
      pq.insert(makePA(1001,"E1",30,"Emergency","Emergency"),1);
      pq.insert(makePA(1002,"R1",40,"Regular","General"),2);
      pq.insert(makePA(1003,"E2",35,"Emergency","Emergency"),1);
      pq.insert(makePA(1004,"R2",25,"Regular","Cardiology"),2);
      pq.insert(makePA(1005,"E3",50,"Emergency","Emergency"),1);
      TEST("countByType returns correct counts");
      CHECK(pq.countByType("Emergency")==3);
      CHECK(pq.countByType("Regular")==2);
      CHECK(pq.countByType("Nonexistent")==0); PASS(); }

    // --- clear ---
    { PriorityQueue pq;
      for(int i=0;i<10;i++) pq.insert(makePA(3000+i,"P",30,"Regular","General"),2);
      TEST("clear empties queue");
      CHECK(pq.size()==10); pq.clear(); CHECK(pq.isEmpty()==true); PASS(); }

    // --- toArray ---
    { PriorityQueue pq;
      pq.insert(makePA(1001,"R1",30,"Regular","Cardiology"),2);
      pq.insert(makePA(1002,"E1",45,"Emergency","Emergency"),1);
      Patient arr[10]; int n = pq.toArray(arr,10);
      TEST("toArray: E first, then R");
      CHECK(n==2); CHECK(arr[0].type=="Emergency"); CHECK(arr[1].type=="Regular"); PASS(); }

    // --- toArray with maxCount ---
    { PriorityQueue pq;
      pq.insert(makePA(1001,"A",30,"Regular","Cardiology"),2);
      pq.insert(makePA(1002,"B",40,"Regular","Neurology"),2);
      pq.insert(makePA(1003,"C",25,"Regular","Orthopedics"),2);
      Patient arr[2]; int n = pq.toArray(arr,2);
      TEST("toArray respects maxCount");
      CHECK(n==2); PASS(); }

    // --- peek on empty ---
    { PriorityQueue pq; Patient p;
      TEST("peek on empty returns false");
      CHECK(pq.peek(p)==false); PASS(); }
}

// ============================================================
// SECTION 4: HistoryStack — test every method
// ============================================================
void test_HistoryStack_AllMethods() {
    cout << "\n=== HistoryStack: All Methods ===\n";

    // --- Constructor + isEmpty + size ---
    { HistoryStack hs;
      TEST("constructor + isEmpty(true) + size(0)");
      CHECK(hs.isEmpty()==true); CHECK(hs.size()==0);
      Patient p; CHECK(hs.pop(p)==false); CHECK(hs.peek(p)==false); PASS(); }

    // --- push + peek + size ---
    { HistoryStack hs;
      hs.push(makePA(1001,"A",30,"Regular","Cardiology"));
      TEST("push + peek + size(1)");
      CHECK(hs.size()==1); Patient o; CHECK(hs.peek(o)==true && o.tokenNumber==1001); PASS(); }

    // --- LIFO order (last in, first out) ---
    { HistoryStack hs;
      hs.push(makePA(1001,"First",30,"Regular","Cardiology"));
      hs.push(makePA(1002,"Second",40,"Regular","Neurology"));
      hs.push(makePA(1003,"Third",25,"Regular","Orthopedics"));
      TEST("pop LIFO order");
      Patient o;
      CHECK(hs.pop(o)==true && o.tokenNumber==1003);
      CHECK(hs.pop(o)==true && o.tokenNumber==1002);
      CHECK(hs.pop(o)==true && o.tokenNumber==1001);
      CHECK(hs.isEmpty()==true); PASS(); }

    // --- pop on empty returns false ---
    { HistoryStack hs; Patient p;
      TEST("pop on empty returns false");
      CHECK(hs.pop(p)==false); PASS(); }

    // --- peek without removing ---
    { HistoryStack hs;
      hs.push(makePA(1001,"Top",30,"Regular","Cardiology"));
      hs.push(makePA(1002,"Second",40,"Regular","Neurology"));
      TEST("peek shows top without removing");
      Patient o; CHECK(hs.peek(o)==true && o.tokenNumber==1002);
      CHECK(hs.size()==2); PASS(); }

    // --- clear ---
    { HistoryStack hs;
      for(int i=0;i<5;i++) hs.push(makePA(4000+i,"P",30,"Regular","General"));
      TEST("clear empties stack");
      CHECK(hs.size()==5); hs.clear(); CHECK(hs.isEmpty()==true); PASS(); }

    // --- toArray LIFO order ---
    { HistoryStack hs;
      hs.push(makePA(1001,"First",30,"Regular","Cardiology"));
      hs.push(makePA(1002,"Second",40,"Regular","Neurology"));
      Patient arr[10]; int n = hs.toArray(arr,10);
      TEST("toArray preserves LIFO order (top first)");
      CHECK(n==2); CHECK(arr[0].tokenNumber==1002); CHECK(arr[1].tokenNumber==1001); PASS(); }

    // --- toArray with maxCount ---
    { HistoryStack hs;
      hs.push(makePA(1001,"A",30,"Regular","Cardiology"));
      hs.push(makePA(1002,"B",40,"Regular","Neurology"));
      hs.push(makePA(1003,"C",25,"Regular","Orthopedics"));
      Patient arr[2]; int n = hs.toArray(arr,2);
      TEST("toArray respects maxCount");
      CHECK(n==2); CHECK(arr[0].tokenNumber==1003); CHECK(arr[1].tokenNumber==1002); PASS(); }

    // --- push after pop ---
    { HistoryStack hs;
      hs.push(makePA(1001,"A",30,"Regular","Cardiology"));
      Patient o; hs.pop(o);
      hs.push(makePA(2001,"B",40,"Regular","Neurology"));
      TEST("push after pop works");
      CHECK(hs.size()==1); CHECK(hs.peek(o)==true && o.tokenNumber==2001); PASS(); }
}

// ============================================================
// SECTION 5: DoctorList — test every method
// ============================================================
void test_DoctorList_AllMethods() {
    cout << "\n=== DoctorList: All Methods ===\n";

    // --- Constructor + size + find on empty ---
    { DoctorList dl;
      TEST("constructor + size(0) + find nullptr");
      CHECK(dl.size()==0); CHECK(dl.findDoctor(1)==nullptr);
      CHECK(dl.findDoctorConst(1)==nullptr); PASS(); }

    // --- addDoctor + size + findDoctor ---
    { DoctorList dl;
      dl.addDoctor(makeDoc(101,"Dr. Smith","Cardiology","Cardiology",true));
      TEST("addDoctor + size(1) + findDoctor");
      CHECK(dl.size()==1); Doctor* f=dl.findDoctor(101);
      CHECK(f!=nullptr && f->name=="Dr. Smith"); PASS(); }

    // --- addDoctor duplicate rejected ---
    { DoctorList dl;
      dl.addDoctor(makeDoc(101,"Dr. A","Cardiology","Cardiology",true));
      TEST("addDoctor rejects duplicate ID");
      CHECK(dl.addDoctor(makeDoc(101,"Dr. B","Neurology","Neurology",true))==false);
      CHECK(dl.size()==1); PASS(); }

    // --- addDoctor across all departments ---
    { DoctorList dl;
      CHECK(dl.addDoctor(makeDoc(1,"Dr.Cardio","Cardiology","Cardiology",true)));
      CHECK(dl.addDoctor(makeDoc(2,"Dr.Neuro","Neurology","Neurology",true)));
      CHECK(dl.addDoctor(makeDoc(3,"Dr.Ortho","Orthopedics","Orthopedics",true)));
      CHECK(dl.addDoctor(makeDoc(4,"Dr.Pedia","Pediatrics","Pediatrics",true)));
      CHECK(dl.addDoctor(makeDoc(5,"Dr.Emerg","Emergency Med","Emergency",true)));
      CHECK(dl.addDoctor(makeDoc(6,"Dr.General","Family Med","General",true)));
      TEST("add 6 doctors all departments"); CHECK(dl.size()==6); PASS(); }

    // --- removeDoctor from middle ---
    { DoctorList dl;
      dl.addDoctor(makeDoc(301,"A","General","General",true));
      dl.addDoctor(makeDoc(302,"B","General","General",true));
      dl.addDoctor(makeDoc(303,"C","General","General",true));
      TEST("removeDoctor from middle");
      CHECK(dl.removeDoctor(302)==true); CHECK(dl.size()==2);
      CHECK(dl.findDoctor(302)==nullptr);
      CHECK(dl.findDoctor(301)!=nullptr); CHECK(dl.findDoctor(303)!=nullptr); PASS(); }

    // --- removeDoctor from head ---
    { DoctorList dl;
      dl.addDoctor(makeDoc(401,"Head","General","General",true));
      dl.addDoctor(makeDoc(402,"Mid","General","General",true));
      dl.addDoctor(makeDoc(403,"Tail","General","General",true));
      TEST("removeDoctor from head");
      CHECK(dl.removeDoctor(401)==true); CHECK(dl.size()==2);
      CHECK(dl.findDoctor(401)==nullptr); PASS(); }

    // --- removeDoctor from tail ---
    { DoctorList dl;
      dl.addDoctor(makeDoc(501,"Head","General","General",true));
      dl.addDoctor(makeDoc(502,"Mid","General","General",true));
      dl.addDoctor(makeDoc(503,"Tail","General","General",true));
      TEST("removeDoctor from tail");
      CHECK(dl.removeDoctor(503)==true); CHECK(dl.size()==2);
      CHECK(dl.findDoctor(503)==nullptr); PASS(); }

    // --- removeDoctor not found ---
    { DoctorList dl;
      dl.addDoctor(makeDoc(601,"A","General","General",true));
      TEST("removeDoctor not found");
      CHECK(dl.removeDoctor(999)==false); CHECK(dl.size()==1); PASS(); }

    // --- toggleAvailability true->false->true ---
    { DoctorList dl;
      dl.addDoctor(makeDoc(701,"Dr.Toggle","General","General",true));
      TEST("toggleAvailability true->false->true");
      CHECK(dl.findDoctor(701)->isAvailable==true);
      CHECK(dl.toggleAvailability(701)==true);
      CHECK(dl.findDoctor(701)->isAvailable==false);
      CHECK(dl.toggleAvailability(701)==true);
      CHECK(dl.findDoctor(701)->isAvailable==true);
      CHECK(dl.toggleAvailability(999)==false); PASS(); }

    // --- findAvailableByDepartment ---
    { DoctorList dl;
      dl.addDoctor(makeDoc(801,"Busy","Cardiology","Cardiology",false));
      dl.addDoctor(makeDoc(802,"Free","Cardiology","Cardiology",true));
      dl.addDoctor(makeDoc(803,"AlsoBusy","Cardiology","Cardiology",false));
      TEST("findAvailableByDepartment returns only available");
      Doctor* f=dl.findAvailableByDepartment("Cardiology");
      CHECK(f!=nullptr && f->doctorID==802 && f->isAvailable==true);
      CHECK(dl.findAvailableByDepartment("Neurology")==nullptr); PASS(); }

    // --- findDoctorConst ---
    { DoctorList dl;
      dl.addDoctor(makeDoc(901,"Dr.Const","General","General",true));
      const Doctor* f = dl.findDoctorConst(901);
      TEST("findDoctorConst returns correct doctor");
      CHECK(f!=nullptr && f->name=="Dr.Const");
      CHECK(dl.findDoctorConst(999)==nullptr); PASS(); }

    // --- fromArray + toArray ---
    { DoctorList dl;
      Doctor arr[] = { makeDoc(1,"Dr.X","General","General",true),
                       makeDoc(2,"Dr.Y","General","General",false),
                       makeDoc(3,"Dr.Z","General","General",true) };
      dl.fromArray(arr,3);
      TEST("fromArray + toArray round-trip");
      CHECK(dl.size()==3);
      Doctor out[10]; int n=dl.toArray(out,10);
      CHECK(n==3); CHECK(out[0].doctorID==1); CHECK(out[1].doctorID==2); CHECK(out[2].doctorID==3);
      CHECK(out[0].isAvailable==true); CHECK(out[1].isAvailable==false); PASS(); }

    // --- clear ---
    { DoctorList dl;
      for(int i=0;i<10;i++) dl.addDoctor(makeDoc(900+i,"Dr","General","General",true));
      TEST("clear empties list");
      CHECK(dl.size()==10); dl.clear(); CHECK(dl.size()==0);
      CHECK(dl.findDoctor(901)==nullptr); PASS(); }

    // --- addDoctor after clear ---
    { DoctorList dl;
      dl.addDoctor(makeDoc(1,"A","General","General",true));
      dl.clear();
      dl.addDoctor(makeDoc(2,"B","General","General",true));
      TEST("addDoctor after clear works");
      CHECK(dl.size()==1); CHECK(dl.findDoctor(2)!=nullptr); PASS(); }
}

// ============================================================
// SECTION 6: Search Functions
// ============================================================
void test_SearchFunctions() {
    cout << "\n=== Search Functions ===\n";

    // Build 30 patients for search tests
    Patient patients[30];
    int n = 0;
    // 10 unique patients
    patients[n++] = makePA(1005,"Alice",30,"Regular","Cardiology");
    patients[n++] = makePA(1003,"Bob",40,"Regular","Neurology");
    patients[n++] = makePA(1001,"Charlie",25,"Emergency","Emergency");
    patients[n++] = makePA(1007,"Diana",35,"Regular","Orthopedics");
    patients[n++] = makePA(1002,"Eve",28,"Regular","Pediatrics");
    patients[n++] = makePA(1009,"Frank",50,"Emergency","Emergency");
    patients[n++] = makePA(1004,"Grace",45,"Regular","General");
    patients[n++] = makePA(1008,"Henry",22,"Regular","Cardiology");
    patients[n++] = makePA(1006,"Iris",33,"Regular","Neurology");
    patients[n++] = makePA(1010,"Jack",60,"Emergency","Emergency");
    // add 20 more with varied names to test linear search
    patients[n++] = makePA(2001,"Karen",30,"Regular","Cardiology");
    patients[n++] = makePA(2002,"Leo",40,"Regular","Neurology");
    patients[n++] = makePA(2003,"Maria",25,"Emergency","Emergency");
    patients[n++] = makePA(2004,"Nathan",35,"Regular","Orthopedics");
    patients[n++] = makePA(2005,"Olivia",28,"Regular","Pediatrics");
    patients[n++] = makePA(2006,"Paul",50,"Emergency","Emergency");
    patients[n++] = makePA(2007,"Quinn",45,"Regular","General");
    patients[n++] = makePA(2008,"Rachel",22,"Regular","Cardiology");
    patients[n++] = makePA(2009,"Sam",33,"Regular","Neurology");
    patients[n++] = makePA(2010,"Tina",60,"Emergency","Emergency");
    patients[n++] = makePA(2011,"Uma",30,"Regular","Cardiology");
    patients[n++] = makePA(2012,"Victor",40,"Regular","Neurology");
    patients[n++] = makePA(2013,"Wendy",25,"Emergency","Emergency");
    patients[n++] = makePA(2014,"Xander",35,"Regular","Orthopedics");
    patients[n++] = makePA(2015,"Yara",28,"Regular","Pediatrics");
    patients[n++] = makePA(2016,"Zack",50,"Emergency","Emergency");
    patients[n++] = makePA(2017,"Amy",45,"Regular","General");
    patients[n++] = makePA(2018,"Ben",22,"Regular","Cardiology");
    patients[n++] = makePA(2019,"Cara",33,"Regular","Neurology");
    patients[n++] = makePA(2020,"Dan",60,"Emergency","Emergency");

    // --- findPatientByToken found ---
    { Patient* f = findPatientByToken(patients, n, 1005);
      TEST("findPatientByToken found"); CHECK(f!=nullptr && f->name=="Alice"); PASS(); }
    // --- findPatientByToken first element ---
    { Patient* f = findPatientByToken(patients, n, patients[0].tokenNumber);
      TEST("findPatientByToken first element"); CHECK(f!=nullptr); PASS(); }
    // --- findPatientByToken last element ---
    { Patient* f = findPatientByToken(patients, n, patients[n-1].tokenNumber);
      TEST("findPatientByToken last element"); CHECK(f!=nullptr && f->name=="Dan"); PASS(); }
    // --- findPatientByToken not found ---
    { Patient* f = findPatientByToken(patients, n, 99999);
      TEST("findPatientByToken not found"); CHECK(f==nullptr); PASS(); }
    // --- findPatientByToken empty array ---
    { Patient* f = findPatientByToken(patients, 0, 1001);
      TEST("findPatientByToken empty array"); CHECK(f==nullptr); PASS(); }

    // --- linearSearchByName exact match ---
    { Patient results[10];
      int count = linearSearchByName(patients, n, "Alice", results, 10);
      TEST("linearSearchByName exact"); CHECK(count==1 && results[0].tokenNumber==1005); PASS(); }
    // --- linearSearchByName case insensitive ---
    { Patient results[10];
      int count = linearSearchByName(patients, n, "alice", results, 10);
      TEST("linearSearchByName case insensitive"); CHECK(count==1); PASS(); }
    // --- linearSearchByName all caps ---
    { Patient results[10];
      int count = linearSearchByName(patients, n, "ALICE", results, 10);
      TEST("linearSearchByName all caps"); CHECK(count==1); PASS(); }
    // --- linearSearchByName not found ---
    { Patient results[10];
      int count = linearSearchByName(patients, n, "NonExistent", results, 10);
      TEST("linearSearchByName not found"); CHECK(count==0); PASS(); }
    // --- linearSearchByName empty string ---
    { Patient results[10];
      int count = linearSearchByName(patients, n, "", results, 10);
      TEST("linearSearchByName empty"); CHECK(count==0); PASS(); }
    // --- linearSearchByName with trimmed spaces ---
    { Patient results[10];
      int count = linearSearchByName(patients, n, "  Alice  ", results, 10);
      TEST("linearSearchByName with spaces around"); CHECK(count==1); PASS(); }

    // --- insertionSortByToken sorts correctly ---
    { Patient copy[30];
      for(int i=0;i<n;i++) copy[i]=patients[i];
      insertionSortByToken(copy, n);
      bool sorted=true;
      for(int i=1;i<n;i++) if(copy[i].tokenNumber<copy[i-1].tokenNumber){sorted=false;break;}
      TEST("insertionSortByToken sorts 30 elements");
      CHECK(sorted==true); CHECK(copy[0].tokenNumber==1001); CHECK(copy[n-1].tokenNumber==2020); PASS(); }

    // --- insertionSortByToken single element ---
    { Patient arr[1] = {makePA(5001,"Z",30,"Regular","Cardiology")};
      insertionSortByToken(arr,1);
      TEST("insertionSortByToken single element"); CHECK(arr[0].tokenNumber==5001); PASS(); }

    // --- insertionSortByToken already sorted ---
    { Patient arr[3] = {makePA(1,"A",30,"Regular","Cardiology"),
                        makePA(2,"B",30,"Regular","Cardiology"),
                        makePA(3,"C",30,"Regular","Cardiology")};
      insertionSortByToken(arr,3);
      TEST("insertionSortByToken already sorted");
      CHECK(arr[0].tokenNumber==1 && arr[1].tokenNumber==2 && arr[2].tokenNumber==3); PASS(); }

    // --- insertionSortByToken reverse sorted ---
    { Patient arr[3] = {makePA(3,"C",30,"Regular","Cardiology"),
                        makePA(2,"B",30,"Regular","Cardiology"),
                        makePA(1,"A",30,"Regular","Cardiology")};
      insertionSortByToken(arr,3);
      TEST("insertionSortByToken reverse sorted");
      CHECK(arr[0].tokenNumber==1 && arr[1].tokenNumber==2 && arr[2].tokenNumber==3); PASS(); }

    // --- binarySearchByToken found ---
    { Patient copy[30]; for(int i=0;i<n;i++) copy[i]=patients[i];
      Patient out;
      TEST("binarySearchByToken found");
      CHECK(binarySearchByToken(copy, n, 1005, out)==true && out.name=="Alice"); PASS(); }

    // --- binarySearchByToken first element ---
    { Patient copy[30]; for(int i=0;i<n;i++) copy[i]=patients[i];
      Patient out;
      TEST("binarySearchByToken first element");
      CHECK(binarySearchByToken(copy, n, 1001, out)==true && out.name=="Charlie"); PASS(); }

    // --- binarySearchByToken last element ---
    { Patient copy[30]; for(int i=0;i<n;i++) copy[i]=patients[i];
      Patient out;
      TEST("binarySearchByToken last element");
      CHECK(binarySearchByToken(copy, n, 2020, out)==true && out.name=="Dan"); PASS(); }

    // --- binarySearchByToken not found ---
    { Patient copy[30]; for(int i=0;i<n;i++) copy[i]=patients[i];
      Patient out;
      TEST("binarySearchByToken not found");
      CHECK(binarySearchByToken(copy, n, 99999, out)==false); PASS(); }

    // --- binarySearchByToken empty array ---
    { Patient out;
      TEST("binarySearchByToken empty array");
      CHECK(binarySearchByToken(nullptr, 0, 1001, out)==false); PASS(); }

    // --- binarySearchByToken single element found ---
    { Patient arr[1] = {makePA(5001,"A",30,"Regular","Cardiology")};
      Patient out;
      TEST("binarySearchByToken single element found");
      CHECK(binarySearchByToken(arr, 1, 5001, out)==true); PASS(); }

    // --- binarySearchByToken single element not found ---
    { Patient arr[1] = {makePA(5001,"A",30,"Regular","Cardiology")};
      Patient out;
      TEST("binarySearchByToken single element not found");
      CHECK(binarySearchByToken(arr, 1, 6000, out)==false); PASS(); }
}

// ============================================================
// SECTION 7: File I/O Tests
// ============================================================
void test_FileIO() {
    cout << "\n=== File I/O Functions ===\n";

    // Start fresh
    remove("test_patients.csv"); remove("test_doctors.csv");
    remove("test_history.csv"); remove("test_token_counter.txt");

    // --- ensureDataFiles creates empty files ---
    { ensureDataFiles();
      ifstream pf("test_patients.csv"); CHECK(pf.good()); pf.close();
      ifstream df("test_doctors.csv"); CHECK(df.good()); df.close();
      ifstream hf("test_history.csv"); CHECK(hf.good()); hf.close();
      ifstream tf("test_token_counter.txt"); int v; tf>>v; CHECK(v==999); tf.close();
      TEST("ensureDataFiles creates 4 files with token=999"); PASS(); }

    // --- savePatients with 30 patients ---
    { Patient saveArr[30];
      for(int i=0;i<30;i++) saveArr[i]=makePA(1001+i,"Patient"+to_string(i),20+i%100,"Regular","Cardiology");
      CHECK(savePatients(saveArr,30)==true);
      Patient loadArr[35]; int loaded=loadPatients(loadArr,35);
      TEST("savePatients/loadPatients with 30 patients");
      CHECK(loaded==30); CHECK(loadArr[0].tokenNumber==1001);
      CHECK(loadArr[29].tokenNumber==1030); CHECK(loadArr[15].name=="Patient15"); PASS(); }

    // --- saveDoctors with 30 doctors ---
    { Doctor saveArr[30];
      for(int i=0;i<30;i++) saveArr[i]=makeDoc(2001+i,"Dr.Doc"+to_string(i),"Specialty"+to_string(i),"General",i%2==0);
      CHECK(saveDoctors(saveArr,30)==true);
      Doctor loadArr[35]; int loaded=loadDoctors(loadArr,35);
      TEST("saveDoctors/loadDoctors with 30 doctors");
      CHECK(loaded==30); CHECK(loadArr[0].doctorID==2001);
      CHECK(loadArr[29].doctorID==2030); CHECK(loadArr[0].isAvailable==true);
      CHECK(loadArr[1].isAvailable==false); PASS(); }

    // --- appendHistory with served + cancelled ---
    { Patient p1=makePA(3001,"ServedA",30,"Regular","Cardiology"); p1.status="Served";
      Patient p2=makePA(3002,"CancelledB",40,"Regular","Neurology"); p2.status="Cancelled";
      Patient p3=makePA(3003,"ServedC",25,"Emergency","Emergency"); p3.status="Served";
      CHECK(appendHistory(p1)==true); CHECK(appendHistory(p2)==true); CHECK(appendHistory(p3)==true);
      Patient loadArr[10]; int loaded=loadHistory(loadArr,10);
      TEST("appendHistory/loadHistory with 3 records");
      CHECK(loaded==3); CHECK(loadArr[0].status=="Served");
      CHECK(loadArr[1].status=="Cancelled"); CHECK(loadArr[2].status=="Served"); PASS(); }

    // --- saveTokenCounter normal ---
    { CHECK(saveTokenCounter(2050)==true);
      int loaded=loadTokenCounter();
      TEST("saveTokenCounter normal value"); CHECK(loaded==2050); PASS(); }

    // --- saveTokenCounter below minimum (floors to 999) ---
    { CHECK(saveTokenCounter(500)==true);
      int loaded=loadTokenCounter();
      TEST("saveTokenCounter below min floors to 999"); CHECK(loaded==999); PASS(); }

    // --- saveTokenCounter at minimum boundary ---
    { CHECK(saveTokenCounter(999)==true);
      int loaded=loadTokenCounter();
      TEST("saveTokenCounter at boundary 999"); CHECK(loaded==999); PASS(); }

    // --- loadPatients from empty file ---
    { remove("test_patients.csv"); ensureDataFiles();
      Patient arr[10]; int loaded=loadPatients(arr,10);
      TEST("loadPatients from empty file"); CHECK(loaded==0); PASS(); }

    // Clean up test files if DELETE_TEST_FILES is set
    if (DELETE_TEST_FILES) {
        remove("test_patients.csv"); remove("test_doctors.csv");
        remove("test_history.csv"); remove("test_token_counter.txt");
    }
}

// ============================================================
// SECTION 8: INTEGRATION — Real-World Simulation
// 30+ patients, 30+ doctors, all methods used together
// ============================================================
void test_Integration() {
    cout << "\n=== INTEGRATION: Real-World Hospital Simulation ===\n";

    // Clean up any leftover test files from previous runs
    remove("test_patients.csv"); remove("test_doctors.csv");
    remove("test_history.csv"); remove("test_token_counter.txt");

    // ========== STEP 1: Create 32 Doctors across all 6 departments ==========
    cout << "  Creating 32 doctors across all departments...\n";
    DoctorList doctors;
    // Cardiology: 6 doctors
    doctors.addDoctor(makeDoc(101,"Dr. Aamir","Interventional Cardiology","Cardiology",true));
    doctors.addDoctor(makeDoc(102,"Dr. Bilal","Echocardiography","Cardiology",true));
    doctors.addDoctor(makeDoc(103,"Dr. Chhavi","Cardiac Surgery","Cardiology",true));
    doctors.addDoctor(makeDoc(104,"Dr. Deepak","Pediatric Cardiology","Cardiology",true));
    doctors.addDoctor(makeDoc(105,"Dr. Elena","Electrophysiology","Cardiology",true));
    doctors.addDoctor(makeDoc(106,"Dr. Farhan","Heart Failure","Cardiology",true));
    // Neurology: 5 doctors
    doctors.addDoctor(makeDoc(201,"Dr. Gauri","Stroke Neurology","Neurology",true));
    doctors.addDoctor(makeDoc(202,"Dr. Harish","Epilepsy","Neurology",true));
    doctors.addDoctor(makeDoc(203,"Dr. Irfan","Movement Disorders","Neurology",true));
    doctors.addDoctor(makeDoc(204,"Dr. Jaya","Neuroimmunology","Neurology",true));
    doctors.addDoctor(makeDoc(205,"Dr. Kamal","Headache Medicine","Neurology",true));
    // Orthopedics: 5 doctors
    doctors.addDoctor(makeDoc(301,"Dr. Laura","Joint Replacement","Orthopedics",true));
    doctors.addDoctor(makeDoc(302,"Dr. Manish","Sports Medicine","Orthopedics",true));
    doctors.addDoctor(makeDoc(303,"Dr. Nisha","Spine Surgery","Orthopedics",true));
    doctors.addDoctor(makeDoc(304,"Dr. Omar","Pediatric Orthopedics","Orthopedics",true));
    doctors.addDoctor(makeDoc(305,"Dr. Priya","Hand Surgery","Orthopedics",true));
    // Pediatrics: 5 doctors
    doctors.addDoctor(makeDoc(401,"Dr. Qasim","General Pediatrics","Pediatrics",true));
    doctors.addDoctor(makeDoc(402,"Dr. Ritu","Neonatology","Pediatrics",true));
    doctors.addDoctor(makeDoc(403,"Dr. Shahid","Pediatric Allergy","Pediatrics",true));
    doctors.addDoctor(makeDoc(404,"Dr. Tina","Pediatric Cardiology","Pediatrics",true));
    doctors.addDoctor(makeDoc(405,"Dr. Umar","Adolescent Medicine","Pediatrics",true));
    // Emergency: 6 doctors
    doctors.addDoctor(makeDoc(501,"Dr. Vikram","Trauma Medicine","Emergency",true));
    doctors.addDoctor(makeDoc(502,"Dr. Wajid","Critical Care","Emergency",true));
    doctors.addDoctor(makeDoc(503,"Dr. Xena","Toxicology","Emergency",true));
    doctors.addDoctor(makeDoc(504,"Dr. Yash","Emergency Ultrasound","Emergency",true));
    doctors.addDoctor(makeDoc(505,"Dr. Zara","Disaster Medicine","Emergency",true));
    doctors.addDoctor(makeDoc(506,"Dr. Ahmed","Pediatric Emergency","Emergency",true));
    // General: 5 doctors
    doctors.addDoctor(makeDoc(601,"Dr. Ben","Family Medicine","General",true));
    doctors.addDoctor(makeDoc(602,"Dr. Clara","Internal Medicine","General",true));
    doctors.addDoctor(makeDoc(603,"Dr. David","Preventive Medicine","General",true));
    doctors.addDoctor(makeDoc(604,"Dr. Emma","Geriatric Medicine","General",true));
    doctors.addDoctor(makeDoc(605,"Dr. Fatima","Sports Health","General",true));

    TEST("32 doctors added successfully"); CHECK(doctors.size()==32); PASS();

    // ========== STEP 2: Create 35 Patients ==========
    cout << "  Creating 35 patients (10 Emergency + 25 Regular)...\n";

    g_tokenCounter = 999; // reset token counter

    PriorityQueue pq;
    RegularQueue rq;
    Patient allPatients[50];
    int patientCount = 0;

    // We'll create patients manually and insert into all data structures
    // just like registerPatient() would do, but without needing cin input.

    auto addPatient = [&](const string& name, int age, const string& type, const string& dept) {
        Patient p = makePatient(++g_tokenCounter, name, age, "0300-"+to_string(1000+rand()%9999),
                                type, dept, "Unassigned", currentTimeHHMM(), "Waiting");
        allPatients[patientCount++] = p;
        pq.insert(p, type == "Emergency" ? 1 : 2);
        if (type == "Regular") rq.enqueue(p);
    };

    // 10 Emergency patients across departments
    addPatient("Bob",      55, "Emergency", "Emergency");
    addPatient("Diana",    45, "Emergency", "Cardiology");
    addPatient("Frank",    60, "Emergency", "Emergency");
    addPatient("Iris",     32, "Emergency", "Neurology");
    addPatient("Karen",    48, "Emergency", "Orthopedics");
    addPatient("Mike",     70, "Emergency", "Cardiology");
    addPatient("Nina",     28, "Emergency", "Pediatrics");
    addPatient("Oscar",    50, "Emergency", "General");
    addPatient("Penny",    35, "Emergency", "Emergency");
    addPatient("Quinn",    42, "Emergency", "Neurology");

    // 25 Regular patients across departments
    addPatient("Alice",    30, "Regular", "Cardiology");
    addPatient("Charlie",  40, "Regular", "Neurology");
    addPatient("Eve",      28, "Regular", "Orthopedics");
    addPatient("Grace",    35, "Regular", "Pediatrics");
    addPatient("Henry",    50, "Regular", "General");
    addPatient("Jack",     22, "Regular", "Cardiology");
    addPatient("Leo",      27, "Regular", "Neurology");
    addPatient("Maria",    33, "Regular", "Orthopedics");
    addPatient("Nathan",   45, "Regular", "Pediatrics");
    addPatient("Olivia",   29, "Regular", "General");
    addPatient("Paul",     55, "Regular", "Cardiology");
    addPatient("Rachel",   31, "Regular", "Neurology");
    addPatient("Sam",      26, "Regular", "Orthopedics");
    addPatient("Tina",     38, "Regular", "Pediatrics");
    addPatient("Uma",      41, "Regular", "General");
    addPatient("Victor",   36, "Regular", "Cardiology");
    addPatient("Wendy",    24, "Regular", "Neurology");
    addPatient("Xander",   47, "Regular", "Orthopedics");
    addPatient("Yara",     39, "Regular", "Pediatrics");
    addPatient("Zack",     52, "Regular", "General");
    addPatient("Amy",      44, "Regular", "Cardiology");
    addPatient("Ben",      23, "Regular", "Neurology");
    addPatient("Cara",     37, "Regular", "Orthopedics");
    addPatient("Dan",      49, "Regular", "Pediatrics");
    addPatient("Eli",      34, "Regular", "General");

    TEST("35 patients registered (10E + 25R)"); CHECK(patientCount==35); PASS();
    TEST("PriorityQueue size = 35"); CHECK(pq.size()==35); PASS();
    TEST("RegularQueue size = 25"); CHECK(rq.size()==25); PASS();

    // ========== STEP 3: Verify Priority Queue Order ==========
    {
        Patient arr[50]; int n = pq.toArray(arr,50);
        TEST("pq: first 10 are Emergency");
        bool ok=true; for(int i=0;i<10;i++) if(arr[i].type!="Emergency"){ok=false;break;}
        CHECK(ok==true); PASS();
        TEST("pq: next 25 are Regular");
        ok=true; for(int i=10;i<35;i++) if(arr[i].type!="Regular"){ok=false;break;}
        CHECK(ok==true); PASS();
    }

    // ========== STEP 4: Verify countByType ==========
    {
        TEST("countByType: 10 Emergency"); CHECK(pq.countByType("Emergency")==10); PASS();
        TEST("countByType: 25 Regular");   CHECK(pq.countByType("Regular")==25);   PASS();
    }

    // ========== STEP 5: Verify RegularQueue FIFO ==========
    {
        Patient arr[30]; int n = rq.toArray(arr,30);
        TEST("rq has 25 regular patients"); CHECK(n==25); PASS();
    }

    // ========== STEP 6: Serve patients (simulate callNextPatient) ==========
    cout << "  Simulating serving patients (needs doctor in same dept)...\n";
    Patient newHistory[50];
    int newHistoryCount = 0;
    int servedCount = 0;

    // Helper to serve one patient
    auto serveNext = [&]() -> bool {
        if (pq.isEmpty()) return false;
        Patient served;
        if (!pq.peek(served)) return false;
        Patient* stored = findPatientByToken(allPatients, patientCount, served.tokenNumber);
        if (stored == nullptr) return false;
        Doctor* doc = doctors.findAvailableByDepartment(stored->department);
        if (doc == nullptr) return false; // no doctor available
        // Serve them
        pq.remove(served);
        if (served.type == "Regular") { Patient ign; rq.removeByToken(served.tokenNumber, ign); }
        stored->status = "Served";
        stored->assignedDoctor = doc->name;
        doc->isAvailable = false;
        newHistory[newHistoryCount++] = *stored;
        servedCount++;
        return true;
    };

    // Serve 10 Emergency patients first (should all have doctors)
    for(int i=0;i<10;i++) { bool ok = serveNext(); if(!ok) break; }
    TEST("All 10 Emergency patients served"); CHECK(servedCount==10); PASS();
    TEST("pq now has 25 Regular patients remaining"); CHECK(pq.size()==25); PASS();
    TEST("rq still has 25 Regular patients"); CHECK(rq.size()==25); PASS();

    // Try to serve more — should still have regulars but doctors may be busy
    // Cardiology had 6 docs, we used 2 (Diana, Mike → 2 cardiology emergencies)
    // Emergency had 6 docs, we used 4 (Bob, Frank, Penny, Oscar? Actually Oscar is General)
    // Let's check which depts have available doctors
    {
        TEST("Dr. Aamir (Cardiology) now busy");   CHECK(doctors.findDoctor(101)->isAvailable==false); PASS();
        // Cardiology dept still has 4 available doctors (102-106)
        Doctor* cardioAvail = doctors.findAvailableByDepartment("Cardiology");
        TEST("Cardiology still has available doctors"); CHECK(cardioAvail!=nullptr); PASS();
    }

    // ========== STEP 7: Cancel some regular patients ==========
    {
        // Cancel Charlie (Regular, Neurology) — patient at index 11
        int cancelToken = allPatients[11].tokenNumber; // Charlie is at index 11 (after 10 emergency)
        Patient* stored = findPatientByToken(allPatients, patientCount, cancelToken);
        CHECK(stored!=nullptr); CHECK(stored->status=="Waiting");

        Patient removed;
        CHECK(pq.removeByToken(cancelToken, removed)==true);
        Patient ign; rq.removeByToken(cancelToken, ign);
        stored->status = "Cancelled";
        newHistory[newHistoryCount++] = *stored;

        TEST("Cancel Charlie (Regular, Neurology)"); PASS();
        TEST("pq size decreased to 24"); CHECK(pq.size()==24); PASS();
        TEST("rq size decreased to 24"); CHECK(rq.size()==24); PASS();
    }
    {
        // Cancel Eve (Regular, Orthopedics) — patient index 12
        int cancelToken = allPatients[12].tokenNumber;
        Patient* stored = findPatientByToken(allPatients, patientCount, cancelToken);
        Patient removed;
        CHECK(pq.removeByToken(cancelToken, removed)==true);
        Patient ign; rq.removeByToken(cancelToken, ign);
        stored->status = "Cancelled";
        newHistory[newHistoryCount++] = *stored;

        TEST("Cancel Eve (Regular, Orthopedics)"); PASS();
        TEST("pq size decreased to 23"); CHECK(pq.size()==23); PASS();
        TEST("rq size decreased to 23"); CHECK(rq.size()==23); PASS();
    }
    {
        // Cancel one more — Maria (Regular, Orthopedics)
        int cancelToken = allPatients[18].tokenNumber;
        Patient* stored = findPatientByToken(allPatients, patientCount, cancelToken);
        Patient removed;
        CHECK(pq.removeByToken(cancelToken, removed)==true);
        Patient ign; rq.removeByToken(cancelToken, ign);
        stored->status = "Cancelled";
        newHistory[newHistoryCount++] = *stored;

        TEST("Cancel Maria (Regular, Orthopedics)"); PASS();
        TEST("pq size decreased to 22"); CHECK(pq.size()==22); PASS();
        TEST("rq size decreased to 22"); CHECK(rq.size()==22); PASS();
    }

    // ========== STEP 8: Search across all patients ==========
    {
        Patient* f = findPatientByToken(allPatients, patientCount, allPatients[0].tokenNumber);
        TEST("findPatientByToken first patient"); CHECK(f!=nullptr); PASS();
    }
    {
        Patient* f = findPatientByToken(allPatients, patientCount, allPatients[34].tokenNumber);
        TEST("findPatientByToken last patient"); CHECK(f!=nullptr && f->name=="Eli"); PASS();
    }
    {
        Patient* f = findPatientByToken(allPatients, patientCount, 99999);
        TEST("findPatientByToken non-existent"); CHECK(f==nullptr); PASS();
    }
    {
        Patient results[10];
        int count = linearSearchByName(allPatients, patientCount, "Alice", results, 10);
        TEST("linearSearchByName Alice"); CHECK(count==1 && results[0].age==30); PASS();
    }
    {
        Patient results[10];
        int count = linearSearchByName(allPatients, patientCount, "bob", results, 10);
        TEST("linearSearchByName bob (case insensitive)"); CHECK(count==1); PASS();
    }
    {
        Patient results[10];
        int count = linearSearchByName(allPatients, patientCount, "NonExistent", results, 10);
        TEST("linearSearchByName non-existent"); CHECK(count==0); PASS();
    }
    {
        Patient copy[50]; for(int i=0;i<patientCount;i++) copy[i]=allPatients[i];
        Patient out;
        bool found = binarySearchByToken(copy, patientCount, allPatients[0].tokenNumber, out);
        TEST("binarySearchByToken first patient"); CHECK(found==true); PASS();
    }
    {
        Patient copy[50]; for(int i=0;i<patientCount;i++) copy[i]=allPatients[i];
        Patient out;
        bool found = binarySearchByToken(copy, patientCount, allPatients[34].tokenNumber, out);
        TEST("binarySearchByToken last patient"); CHECK(found==true && out.name=="Eli"); PASS();
    }
    {
        Patient copy[50]; for(int i=0;i<patientCount;i++) copy[i]=allPatients[i];
        Patient out;
        bool found = binarySearchByToken(copy, patientCount, 99999, out);
        TEST("binarySearchByToken not found"); CHECK(found==false); PASS();
    }

    // ========== STEP 9: Toggle doctor availability ==========
    {
        CHECK(doctors.toggleAvailability(101)==true);  // Dr. Aamir was busy, now available
        TEST("toggleAvailability Dr. Aamir busy->available");
        CHECK(doctors.findDoctor(101)->isAvailable==true); PASS();
    }
    {
        CHECK(doctors.toggleAvailability(101)==true);  // back to busy
        TEST("toggleAvailability Dr. Aamir available->busy");
        CHECK(doctors.findDoctor(101)->isAvailable==false); PASS();
    }
    {
        CHECK(doctors.toggleAvailability(99999)==false); // non-existent
        TEST("toggleAvailability non-existent doctor"); PASS();
    }

    // ========== STEP 10: Find available doctors by department ==========
    {
        // Cardiology: 6 doctors total, 2 used (Diana, Mike emergencies), 4 available
        Doctor* d = doctors.findAvailableByDepartment("Cardiology");
        TEST("Cardiology still has available doctors");
        CHECK(d!=nullptr && d->isAvailable==true); PASS();
    }
    {
        // Toggle all Cardiology doctors to busy, then check none available
        doctors.findDoctor(102)->isAvailable=false;
        doctors.findDoctor(103)->isAvailable=false;
        doctors.findDoctor(104)->isAvailable=false;
        doctors.findDoctor(105)->isAvailable=false;
        doctors.findDoctor(106)->isAvailable=false;
        Doctor* d = doctors.findAvailableByDepartment("Cardiology");
        TEST("No available Cardiology doctors after making all busy");
        CHECK(d==nullptr); PASS();
    }

    // ========== STEP 11: HistoryStack operations ==========
    {
        HistoryStack hs;
        // Push all served/cancelled history
        for(int i=0;i<newHistoryCount;i++) hs.push(newHistory[i]);
        TEST("History has 13 records (10 served + 3 cancelled)");
        CHECK(hs.size()==13); PASS();

        Patient top;
        hs.peek(top);
        TEST("Peek top is most recent");
        CHECK(top.status=="Cancelled"); PASS(); // last was Maria cancelled

        // Pop and verify order
        int countServed=0, countCancelled=0;
        Patient p;
        while(hs.pop(p)) {
            if(p.status=="Served") countServed++;
            if(p.status=="Cancelled") countCancelled++;
        }
        TEST("History: 10 served + 3 cancelled");
        CHECK(countServed==10 && countCancelled==3); PASS();
        TEST("History empty after pop all");
        CHECK(hs.isEmpty()==true); PASS();
    }

    // ========== STEP 12: rebuildQueues ==========
    {
        PriorityQueue newPQ;
        RegularQueue newRQ;
        rebuildQueues(newPQ, newRQ, allPatients, patientCount);
        TEST("rebuildQueues: 22 waiting patients");
        CHECK(newPQ.size()==22); // 35 - 10 served - 3 cancelled = 22
        CHECK(newRQ.size()==22); PASS();
        TEST("rebuildQueues: no Emergency (all were served)");
        CHECK(newPQ.countByType("Emergency")==0); PASS();
        TEST("rebuildQueues: 22 Regular");
        CHECK(newPQ.countByType("Regular")==22); PASS();
    }

    // ========== STEP 13: fromArray + toArray round-trip ==========
    {
        DoctorList dl2;
        Doctor arr[35]; int n = doctors.toArray(arr, 35);
        dl2.fromArray(arr, n);
        TEST("fromArray/toArray round-trip preserves all 32 doctors");
        CHECK(dl2.size()==32);
        CHECK(dl2.findDoctor(101)!=nullptr);
        CHECK(dl2.findDoctor(605)!=nullptr); PASS();
    }

    // ========== STEP 14: File I/O with large data ==========
    {
        // Save all patients
        CHECK(savePatients(allPatients, patientCount)==true);
        Patient loadedP[50];
        int loaded = loadPatients(loadedP, 50);
        TEST("savePatients/loadPatients 35 patients");
        CHECK(loaded==35); PASS();

        // Save all doctors
        Doctor docArr[35];
        int nd = doctors.toArray(docArr, 35);
        CHECK(saveDoctors(docArr, nd)==true);
        Doctor loadedD[35];
        int loadedD2 = loadDoctors(loadedD, 35);
        TEST("saveDoctors/loadDoctors 32 doctors");
        CHECK(loadedD2==32); PASS();

        // Append all history
        Patient histArr[50];
        for(int i=0;i<newHistoryCount;i++) {
            CHECK(appendHistory(newHistory[i])==true);
        }
        Patient loadedH[50];
        int loadedH2 = loadHistory(loadedH, 50);
        TEST("appendHistory/loadHistory 13 history records");
        CHECK(loadedH2==13); PASS();

        // Token counter
        CHECK(saveTokenCounter(g_tokenCounter)==true);
        int loadedToken = loadTokenCounter();
        TEST("saveTokenCounter/loadTokenCounter preserves value");
        CHECK(loadedToken == g_tokenCounter); PASS();
    }

    // ========== STEP 15: findDoctorConst (read-only) ==========
    {
        const DoctorList& ref = doctors;
        const Doctor* d = ref.findDoctorConst(101);
        TEST("findDoctorConst returns doctor");
        CHECK(d!=nullptr && d->name=="Dr. Aamir"); PASS();
        const Doctor* d2 = ref.findDoctorConst(99999);
        TEST("findDoctorConst non-existent returns nullptr");
        CHECK(d2==nullptr); PASS();
    }

    // ========== STEP 16: makeDefaultPatient ==========
    {
        Patient p = makeDefaultPatient();
        TEST("makeDefaultPatient all fields correct");
        CHECK(p.tokenNumber==0 && p.name=="" && p.age==0 &&
              p.contactNumber=="" && p.type=="Regular" &&
              p.assignedDoctor=="Unassigned" && p.status=="Waiting"); PASS();
    }

    // Clean up test files
    if (DELETE_TEST_FILES) {
        remove("test_patients.csv"); remove("test_doctors.csv");
        remove("test_history.csv"); remove("test_token_counter.txt");
    }

    cout << "  Integration simulation completed successfully!\n";
}

// ============================================================
// MAIN: Run everything
// ============================================================
int main() {
    cout << "============================================================\n";
    cout << "  HOSPITAL TMS — ULTIMATE COMPREHENSIVE TEST SUITE\n";
    cout << "  30+ patients | 30+ doctors | All 6 departments\n";
    cout << "  Every class method + every function exercised\n";
    cout << "============================================================\n\n";

    // SECTION 1: Utility
    test_trim();
    test_toLower();
    test_isValidName();
    test_isValidAge();
    test_isValidContact();
    test_isValidDepartment();
    test_currentTimeHHMM();
    test_estimateWaitMinutes();
    test_makeDefaultPatient();

    // SECTION 2: RegularQueue — every method
    test_RegularQueue_AllMethods();

    // SECTION 3: PriorityQueue — every method
    test_PriorityQueue_AllMethods();

    // SECTION 4: HistoryStack — every method
    test_HistoryStack_AllMethods();

    // SECTION 5: DoctorList — every method
    test_DoctorList_AllMethods();

    // SECTION 6: Search — all algorithms
    test_SearchFunctions();

    // SECTION 7: File I/O
    test_FileIO();

    // SECTION 8: Integration — real-world simulation
    test_Integration();

    // ---- Results ----
    cout << "\n============================================================\n";
    cout << "  FINAL RESULTS\n";
    cout << "============================================================\n";
    cout << "  Total Tests : " << (testsPassed + testsFailed) << "\n";
    cout << "  Passed      : " << testsPassed << "\n";
    cout << "  Failed      : " << testsFailed << "\n";
    cout << "============================================================\n";

    if (testsFailed == 0)
        cout << "  ALL TESTS PASSED!\n";
    else
        cout << "  WARNING: " << testsFailed << " TESTS FAILED\n";
    cout << "============================================================\n";

    return testsFailed > 0 ? 1 : 0;
}