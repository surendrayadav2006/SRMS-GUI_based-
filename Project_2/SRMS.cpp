#include <iostream>
#include <vector>
#include <stack>
#include <fstream>
#include <sstream>
#include <string>
#include <algorithm>
#include <iomanip>
#include <limits>

using namespace std;

struct Student {
    int id;
    string name;
    int age;
    string dept;
    double cgpa;

    Student() { id = 0; age = 0; cgpa = 0.0; }
    Student(int _id, string _name, int _age, string _dept, double _cgpa) {
        id = _id; name = _name; age = _age; dept = _dept; cgpa = _cgpa;
    }
};

class StudentManagementSystem {
    vector<Student> students;
    stack<Student> deletedStack; // for undo last delete
    const string filename = "students.csv";
    int nextId;

public:
    StudentManagementSystem() {
        loadFromFile();
        nextId = computeNextId();
    }

    // ---------- File handling ----------
    void loadFromFile() {
        students.clear();
        ifstream fin(filename);
        if(!fin.is_open()) return;

        string line;
        while(getline(fin, line)) {
            if(line.size() == 0) continue;
            stringstream ss(line);
            string token;
            vector<string> parts;
            while(getline(ss, token, ',')) parts.push_back(token);

            if(parts.size() < 5) continue;
            int id = stoi(parts[0]);
            string name = parts[1];
            int age = stoi(parts[2]);
            string dept = parts[3];
            double cgpa = stod(parts[4]);

            students.emplace_back(id, name, age, dept, cgpa);
        }
        fin.close();
    }

    void saveToFile() {
        ofstream fout(filename, ios::trunc);
        for(auto &s : students) {
            // writing as CSV: id,name,age,dept,cgpa
            fout << s.id << "," << s.name << "," << s.age << "," << s.dept << "," << fixed << setprecision(2) << s.cgpa << "\n";
        }
        fout.close();
    }

    int computeNextId() {
        int mx = 1000;
        for(auto &s : students) if(s.id > mx) mx = s.id;
        return mx + 1;
    }

    // ---------- Utility ----------
    string getStatus(double cgpa) {
        if(cgpa >= 9.0) return "Excellent";
        if(cgpa >= 7.0) return "Good";
        if(cgpa >= 5.0) return "Average";
        return "Needs Improvement";
    }

    void printTableHeader() {
        cout << "-------------------------------------------------------------------------------\n";
        cout << left << setw(6) << "ID" << setw(22) << "Name" << setw(6) << "Age" << setw(12) << "Department" << setw(8) << "CGPA" << setw(18) << "Status" << "\n";
        cout << "-------------------------------------------------------------------------------\n";
    }

    void printStudentRow(const Student &s) {
        cout << left << setw(6) << s.id << setw(22) << s.name << setw(6) << s.age << setw(12) << s.dept
             << setw(8) << fixed << setprecision(2) << s.cgpa << setw(18) << getStatus(s.cgpa) << "\n";
    }

    // ---------- Core operations ----------
    void addStudent() {
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        string name, dept;
        int age;
        double cgpa;

        cout << "Enter student name: ";
        getline(cin, name);
        cout << "Enter age: ";
        while(!(cin >> age) || age <= 0) {
            cout << "Invalid age. Enter again: ";
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
        }
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Enter department: ";
        getline(cin, dept);

        cout << "Enter CGPA (0 - 10): ";
        while(true) {
            if(!(cin >> cgpa)) {
                cout << "Invalid input. Enter numeric CGPA (0 - 10): ";
                cin.clear();
                cin.ignore(numeric_limits<streamsize>::max(), '\n');
                continue;
            }
            if(cgpa < 0.0 || cgpa > 10.0) {
                cout << "Invalid CGPA! Must be between 0 and 10. Enter again: ";
                continue;
            }
            break;
        }

        int assignedId = nextId++;
        Student s(assignedId, name, age, dept, cgpa);
        students.push_back(s);
        saveToFile();
        cout << "Student added. Assigned ID: " << assignedId << "\n";
    }

    void displayAll() {
        if(students.empty()) {
            cout << "No records to display.\n";
            return;
        }
        printTableHeader();
        for(auto &s : students) printStudentRow(s);
        cout << "-------------------------------------------------------------------------------\n";
        cout << "Total students: " << students.size() << "\n";
    }

    void searchMenu() {
        cout << "\nSearch by:\n1. ID\n2. Name\n3. Department\nEnter choice: ";
        int ch; cin >> ch;
        if(ch == 1) searchById();
        else if(ch == 2) searchByName();
        else if(ch == 3) searchByDept();
        else cout << "Invalid choice.\n";
    }

    void searchById() {
        int id; cout << "Enter ID: "; cin >> id;
        for(auto &s : students) {
            if(s.id == id) {
                printTableHeader();
                printStudentRow(s);
                cout << "-------------------------------------------------------------------------------\n";
                return;
            }
        }
        cout << "No student found with ID " << id << ".\n";
    }

    void searchByName() {
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        string name; cout << "Enter full or partial name: ";
        getline(cin, name);
        bool found = false;
        printTableHeader();
        for(auto &s : students) {
            string lname = s.name;
            // simple case-insensitive search
            string a = lname, b = name;
            transform(a.begin(), a.end(), a.begin(), ::tolower);
            transform(b.begin(), b.end(), b.begin(), ::tolower);
            if(a.find(b) != string::npos) {
                printStudentRow(s);
                found = true;
            }
        }
        if(!found) cout << "No matching students found.\n";
        else cout << "-------------------------------------------------------------------------------\n";
    }

    void searchByDept() {
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        string dept; cout << "Enter department: ";
        getline(cin, dept);
        bool found = false;
        printTableHeader();
        for(auto &s : students) {
            string a = s.dept, b = dept;
            transform(a.begin(), a.end(), a.begin(), ::tolower);
            transform(b.begin(), b.end(), b.begin(), ::tolower);
            if(a == b) {
                printStudentRow(s);
                found = true;
            }
        }
        if(!found) cout << "No students in department " << dept << ".\n";
        else cout << "-------------------------------------------------------------------------------\n";
    }

    void updateStudent() {
        int id; cout << "Enter ID to update: "; cin >> id;
        for(auto &s : students) {
            if(s.id == id) {
                cin.ignore(numeric_limits<streamsize>::max(), '\n');
                cout << "Updating student (leave blank to keep current value)\n";
                cout << "Current name: " << s.name << "\nNew name: ";
                string name;
                getline(cin, name);
                if(name.size()) s.name = name;

                cout << "Current age: " << s.age << "\nNew age (0 to skip): ";
                int age; 
                if(cin >> age) {
                    if(age > 0) s.age = age;
                } else {
                    cin.clear();
                }
                cin.ignore(numeric_limits<streamsize>::max(), '\n');

                cout << "Current department: " << s.dept << "\nNew department: ";
                string dept; getline(cin, dept);
                if(dept.size()) s.dept = dept;

                cout << "Current CGPA: " << fixed << setprecision(2) << s.cgpa << "\nNew CGPA (-1 to skip): ";
                double cg;
                while(true) {
                    string tmp;
                    getline(cin, tmp);
                    if(tmp.size() == 0) break;
                    try {
                        cg = stod(tmp);
                    } catch(...) { cout << "Invalid input. Enter numeric CGPA (-1 to skip): "; continue; }
                    if(cg == -1) break;
                    if(cg < 0.0 || cg > 10.0) { cout << "Invalid CGPA! Enter between 0 and 10: "; continue; }
                    s.cgpa = cg;
                    break;
                }

                saveToFile();
                cout << "Record updated.\n";
                return;
            }
        }
        cout << "No student found with ID " << id << ".\n";
    }

    void deleteStudent() {
        int id; cout << "Enter ID to delete: "; cin >> id;
        for(size_t i = 0; i < students.size(); ++i) {
            if(students[i].id == id) {
                deletedStack.push(students[i]); // push for undo
                students.erase(students.begin() + i);
                saveToFile();
                cout << "Student with ID " << id << " deleted. You can undo this (option in menu).\n";
                return;
            }
        }
        cout << "No student found with ID " << id << ".\n";
    }

    void undoLastDelete() {
        if(deletedStack.empty()) {
            cout << "Nothing to undo.\n";
            return;
        }
        Student s = deletedStack.top(); deletedStack.pop();
        students.push_back(s);
        saveToFile();
        cout << "Delete undone for student ID " << s.id << ".\n";
    }

    void countStudents() {
        cout << "Total students: " << students.size() << "\n";
    }

    void sortMenu() {
        cout << "\nSort by:\n1. ID (ascending)\n2. Name (A-Z)\n3. CGPA (descending)\nEnter choice: ";
        int ch; cin >> ch;
        if(ch == 1) sortById();
        else if(ch == 2) sortByName();
        else if(ch == 3) sortByCgpa();
        else cout << "Invalid choice.\n";
    }

    void sortById() {
        sort(students.begin(), students.end(), [](const Student &a, const Student &b){ return a.id < b.id; });
        saveToFile();
        cout << "Sorted by ID.\n";
    }

    void sortByName() {
        sort(students.begin(), students.end(), [](const Student &a, const Student &b){
            string A = a.name, B = b.name;
            transform(A.begin(), A.end(), A.begin(), ::tolower);
            transform(B.begin(), B.end(), B.begin(), ::tolower);
            return A < B;
        });
        saveToFile();
        cout << "Sorted by Name.\n";
    }

    void sortByCgpa() {
        sort(students.begin(), students.end(), [](const Student &a, const Student &b){ return a.cgpa > b.cgpa; });
        saveToFile();
        cout << "Sorted by CGPA (highest first).\n";
    }

    void showTopper() {
        if(students.empty()) { cout << "No records.\n"; return; }
        auto it = max_element(students.begin(), students.end(), [](const Student &a, const Student &b){ return a.cgpa < b.cgpa; });
        cout << "Top Student:\n";
        printTableHeader();
        printStudentRow(*it);
        cout << "-------------------------------------------------------------------------------\n";
    }

    void showByDepartment() {
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        string dept; cout << "Enter department: "; getline(cin, dept);
        bool found = false;
        printTableHeader();
        for(auto &s : students) {
            string a = s.dept, b = dept;
            transform(a.begin(), a.end(), a.begin(), ::tolower);
            transform(b.begin(), b.end(), b.begin(), ::tolower);
            if(a == b) { printStudentRow(s); found = true; }
        }
        if(!found) cout << "No students in department " << dept << ".\n";
        else cout << "-------------------------------------------------------------------------------\n";
    }

    // ---------- destructor ----------
    ~StudentManagementSystem() {
        saveToFile();
    }
};

// ---------- Simple login ----------
bool login() {
    string user, pass;
    const string correctUser = "admin";
    const string correctPass = "1234";
    int attempts = 3;

    while(attempts > 0) {
        cout << "=== LOGIN REQUIRED ===\n";
        cout << "Username: ";
        cin >> user;
        cout << "Password: ";
        cin >> pass;
        if(user == correctUser && pass == correctPass) {
            cout << "Login successful. Welcome!\n";
            return true;
        } else {
            attempts--;
            cout << "Incorrect credentials! Attempts left: " << attempts << "\n";
        }
    }
    cout << "Too many failed attempts. Exiting...\n";
    return false;
}

int main() {
    if(!login()) return 0;

    StudentManagementSystem sms;
    int choice;

    while(true) {
        cout << "\n================ STUDENT RECORD MANAGEMENT SYSTEM ================\n";
        cout << "1. Add Student\n";
        cout << "2. Display All Students\n";
        cout << "3. Search Students\n";
        cout << "4. Update Student by ID\n";
        cout << "5. Delete Student by ID\n";
        cout << "6. Count Total Students\n";
        cout << "7. Sort Students\n";
        cout << "8. Show Topper\n";
        cout << "9. Show Students by Department\n";
        cout << "10. Undo Last Delete\n";
        cout << "0. Exit\n";
        cout << "=================================================================\n";
        cout << "Enter your choice: ";
        if(!(cin >> choice)) {
            cout << "Invalid input.\n";
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            continue;
        }

        switch(choice) {
            case 1: sms.addStudent(); break;
            case 2: sms.displayAll(); break;
            case 3: sms.searchMenu(); break;
            case 4: sms.updateStudent(); break;
            case 5: sms.deleteStudent(); break;
            case 6: sms.countStudents(); break;
            case 7: sms.sortMenu(); break;
            case 8: sms.showTopper(); break;
            case 9: sms.showByDepartment(); break;
            case 10: sms.undoLastDelete(); break;
            case 0:
                cout << "Exiting... Goodbye!\n";
                return 0;
            default:
                cout << "Invalid choice. Try again.\n";
        }
    }

    return 0;
}
