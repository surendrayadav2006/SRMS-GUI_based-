#include "SRMS.h"
#include <algorithm>
#include <fstream>
#include <iomanip>
#include <limits>
#include <sstream>

using namespace std;

StudentManagementSystem::StudentManagementSystem() {
  loadFromFile();
  nextId = computeNextId();
}

StudentManagementSystem::~StudentManagementSystem() { saveToFile(); }

void StudentManagementSystem::loadFromFile() {
  students.clear();
  ifstream fin(filename);
  if (!fin.is_open())
    return;

  string line;
  while (getline(fin, line)) {
    if (line.size() == 0)
      continue;
    stringstream ss(line);
    string token;
    vector<string> parts;
    while (getline(ss, token, ','))
      parts.push_back(token);

    if (parts.size() < 5)
      continue;
    int id = stoi(parts[0]);
    string name = parts[1];
    int age = stoi(parts[2]);
    string dept = parts[3];
    double cgpa = stod(parts[4]);

    students.emplace_back(id, name, age, dept, cgpa);
  }
  fin.close();
}

void StudentManagementSystem::saveToFile() {
  ofstream fout(filename, ios::trunc);
  for (auto &s : students) {
    fout << s.id << "," << s.name << "," << s.age << "," << s.dept << ","
         << fixed << setprecision(2) << s.cgpa << "\n";
  }
  fout.close();
}

int StudentManagementSystem::computeNextId() {
  int mx = 1000;
  for (auto &s : students)
    if (s.id > mx)
      mx = s.id;
  return mx + 1;
}

string StudentManagementSystem::getStatus(double cgpa) {
  if (cgpa >= 9.0)
    return "Excellent";
  if (cgpa >= 7.0)
    return "Good";
  if (cgpa >= 5.0)
    return "Average";
  return "Needs Improvement";
}

void StudentManagementSystem::addStudent(string name, int age, string dept,
                                         double cgpa) {
  int assignedId = nextId++;
  Student s(assignedId, name, age, dept, cgpa);
  students.push_back(s);
  saveToFile();
}

bool StudentManagementSystem::updateStudent(int id, string name, int age,
                                            string dept, double cgpa) {
  for (auto &s : students) {
    if (s.id == id) {
      if (!name.empty())
        s.name = name;
      if (age > 0)
        s.age = age;
      if (!dept.empty())
        s.dept = dept;
      if (cgpa >= 0)
        s.cgpa = cgpa;
      saveToFile();
      return true;
    }
  }
  return false;
}

bool StudentManagementSystem::deleteStudent(int id) {
  for (size_t i = 0; i < students.size(); ++i) {
    if (students[i].id == id) {
      deletedStack.push(students[i]);
      students.erase(students.begin() + i);
      saveToFile();
      return true;
    }
  }
  return false;
}

bool StudentManagementSystem::undoLastDelete() {
  if (deletedStack.empty())
    return false;
  Student s = deletedStack.top();
  deletedStack.pop();
  students.push_back(s);
  saveToFile();
  return true;
}

Student *StudentManagementSystem::getStudentById(int id) {
  for (auto &s : students) {
    if (s.id == id)
      return &s;
  }
  return nullptr;
}

vector<Student> StudentManagementSystem::searchByName(string name) {
  vector<Student> result;
  string b = name;
  transform(b.begin(), b.end(), b.begin(), ::tolower);
  for (auto &s : students) {
    string a = s.name;
    transform(a.begin(), a.end(), a.begin(), ::tolower);
    if (a.find(b) != string::npos) {
      result.push_back(s);
    }
  }
  return result;
}

vector<Student> StudentManagementSystem::searchByDept(string dept) {
  vector<Student> result;
  string b = dept;
  transform(b.begin(), b.end(), b.begin(), ::tolower);
  for (auto &s : students) {
    string a = s.dept;
    transform(a.begin(), a.end(), a.begin(), ::tolower);
    if (a == b) {
      result.push_back(s);
    }
  }
  return result;
}

void StudentManagementSystem::sortById() {
  sort(students.begin(), students.end(),
       [](const Student &a, const Student &b) { return a.id < b.id; });
  saveToFile();
}

void StudentManagementSystem::sortByName() {
  sort(students.begin(), students.end(),
       [](const Student &a, const Student &b) {
         string A = a.name, B = b.name;
         transform(A.begin(), A.end(), A.begin(), ::tolower);
         transform(B.begin(), B.end(), B.begin(), ::tolower);
         return A < B;
       });
  saveToFile();
}

void StudentManagementSystem::sortByCgpa() {
  sort(students.begin(), students.end(),
       [](const Student &a, const Student &b) { return a.cgpa > b.cgpa; });
  saveToFile();
}

Student *StudentManagementSystem::getTopStudent() {
  if (students.empty())
    return nullptr;
  auto it = max_element(
      students.begin(), students.end(),
      [](const Student &a, const Student &b) { return a.cgpa < b.cgpa; });
  return &(*it);
}
