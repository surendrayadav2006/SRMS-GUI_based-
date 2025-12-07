#ifndef SRMS_H
#define SRMS_H

#include <iostream>
#include <stack>
#include <string>
#include <vector>

using namespace std;

struct Student {
  int id;
  string name;
  int age;
  string dept;
  double cgpa;

  Student() {
    id = 0;
    age = 0;
    cgpa = 0.0;
  }
  Student(int _id, string _name, int _age, string _dept, double _cgpa) {
    id = _id;
    name = _name;
    age = _age;
    dept = _dept;
    cgpa = _cgpa;
  }
};

class StudentManagementSystem {
public:
  vector<Student> students;
  stack<Student> deletedStack; // for undo last delete
  const string filename = "students.csv";
  int nextId;

  StudentManagementSystem();
  ~StudentManagementSystem();

  // File handling
  void loadFromFile();
  void saveToFile();
  int computeNextId();

  // Utility
  string getStatus(double cgpa);

  // Core operations (Logic only, no UI)
  void addStudent(string name, int age, string dept, double cgpa);
  bool updateStudent(int id, string name, int age, string dept, double cgpa);
  bool deleteStudent(int id);
  bool undoLastDelete();

  // Search helpers
  Student *getStudentById(int id);
  vector<Student> searchByName(string name);
  vector<Student> searchByDept(string dept);

  // Sorting
  void sortById();
  void sortByName();
  void sortByCgpa();

  // Stats
  Student *getTopStudent();
};

#endif
