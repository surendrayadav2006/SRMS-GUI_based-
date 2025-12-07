# Student Record Management System (GUI Edition)

This project is a modern, high-performance **Student Record Management System (SRMS)** for macOS. It has evolved from a simple console application into a full-featured Graphical User Interface (GUI) application.

The system uses **C++** for its core logic, **Objective-C++** for system integration, and **Metal** with **Dear ImGui** for rendering a fast, responsive interface.

---

##  Key Features

###  **1. Secure Admin Login**
- Graphical login screen.
- Default credentials check (admin/admin123).
- Error feedback for invalid login attempts.

###  **2. Interactive Dashboard**
- **Data Table**: View all student records in a sortable, resizable grid.
- **Real-time Search**: instantly filter by Name or Department.
- **Status Indicators**: Automatic classification of performance (Excellent, Good, etc.) based on CGPA.

###  **3. CRUD Operations**
- **Add**: Popup modal form with data validation (e.g., CGPA 0-10).
- **Edit**: Modify existing records in-place via a modal dialog.
- **Delete**: Remove records with a single click.
- **Undo**: Ability to revert the last accidental deletion.

###  **4. Advanced Analytics & Tools**
- **Topper View**: Instantly identify the highest-performing student.
- **Sorting**: Sort by ID, Name, or CGPA via the menu bar.
- **File Persistence**: All changes are automatically saved to `students.csv`.

---

##  Technology Stack & Framework

This application demonstrates how to build a professional tool on macOS without relying on heavy frameworks like Electron or Qt.

| Component | Technology | Description |
| :--- | :--- | :--- |
| **Core Logic** | **C++ (C++11)** | Handles data structures (`std::vector`, `std::map`), file I/O, and business rules. |
| **System Layer** | **Objective-C++ (.mm)** | Bridges C++ code with macOS Cocoa (AppKit) APIs for window creation and event handling. |
| **Rendering** | **Metal API** | Apple's low-level, low-overhead hardware-accelerated 3D graphic and compute shader API. Used for drawing the UI. |
| **GUI Library** | **Dear ImGui** | An immediate-mode GUI library designed for real-time applications. It allows for rapid iteration and dynamic interfaces. |

---

##  Project Structure

- **`main_gui.mm`**: The main entry point. It sets up the macOS window, initializes the Metal renderer, and contains the ImGui drawing code (the "View" layer).
- **`SRMS_Core.cpp` / `SRMS.h`**: The backend logic. It manages the student database and file persistence (the "Model" layer).
- **`imgui/`**: Contains the source code for the Dear ImGui library.
- **`Makefile`**: Script to compile and link the C++, Objective-C, and Metal components.

---

##  How to Compile and Run

### Prerequisites
- macOS
- Xcode Command Line Tools (installed via `xcode-select --install`)

### Build Steps

1. Open your terminal and navigate to the project folder.
2. Compile the application using `make`:
   ```bash
   make
   ```
3. Run the application:
   ```bash
   ./srms_gui
   ```

### Cleaning Up
To remove build artifacts:
```bash
make clean
```