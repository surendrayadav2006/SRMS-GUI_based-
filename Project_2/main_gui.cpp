#include "imgui/backends/imgui_impl_glfw.h"
#include "imgui/backends/imgui_impl_opengl3.h"
#include "imgui/imgui.h"
#include <GLFW/glfw3.h> // Will drag system OpenGL headers
#include <stdio.h>

#include "SRMS.h"

static void glfw_error_callback(int error, const char *description) {
  fprintf(stderr, "Glfw Error %d: %s\n", error, description);
}

// Global Application State
StudentManagementSystem sms;

// State for "Add Student" form
char add_name[128] = "";
int add_age = 0;
char add_dept[64] = "";
float add_cgpa = 0.0f;

// State for "Search"
char search_query[128] = "";
int search_mode = 0; // 0=All, 1=ID, 2=Name, 3=Dept
vector<Student> current_display_list;
bool need_refresh = true;

// State for "Edit"
bool show_edit_modal = false;
Student edit_student_copy;

void RefreshList() {
  if (search_mode == 0) {
    current_display_list = sms.students;
  } else if (search_mode == 2 && strlen(search_query) > 0) {
    current_display_list = sms.searchByName(search_query);
  } else if (search_mode == 3 && strlen(search_query) > 0) {
    current_display_list = sms.searchByDept(search_query);
  } else {
    current_display_list = sms.students;
  }
}

void RenderDashboard() {
  ImGui::Text("Total Students: %lu", sms.students.size());

  ImGui::SameLine();
  if (ImGui::Button("Add Student")) {
    ImGui::OpenPopup("Add Student Modal");
  }

  ImGui::Separator();

  // Search Bar
  ImGui::Text("Search:");
  ImGui::SameLine();
  if (ImGui::InputText("Query", search_query, IM_ARRAYSIZE(search_query))) {
    if (strlen(search_query) > 0)
      search_mode = 2; // Default to name
    else
      search_mode = 0;
    RefreshList();
  }

  // Table
  if (ImGui::BeginTable("StudentsTable", 6,
                        ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg |
                            ImGuiTableFlags_Resizable)) {
    ImGui::TableSetupColumn("ID", ImGuiTableColumnFlags_WidthFixed, 50.0f);
    ImGui::TableSetupColumn("Name");
    ImGui::TableSetupColumn("Age", ImGuiTableColumnFlags_WidthFixed, 40.0f);
    ImGui::TableSetupColumn("Department");
    ImGui::TableSetupColumn("CGPA", ImGuiTableColumnFlags_WidthFixed, 50.0f);
    ImGui::TableSetupColumn("Actions", ImGuiTableColumnFlags_WidthFixed,
                            100.0f);
    ImGui::TableHeadersRow();

    if (need_refresh) {
      RefreshList();
      need_refresh = false;
    }

    for (auto &s : current_display_list) {
      ImGui::TableNextRow();
      ImGui::TableSetColumnIndex(0);
      ImGui::Text("%d", s.id);
      ImGui::TableSetColumnIndex(1);
      ImGui::Text("%s", s.name.c_str());
      ImGui::TableSetColumnIndex(2);
      ImGui::Text("%d", s.age);
      ImGui::TableSetColumnIndex(3);
      ImGui::Text("%s", s.dept.c_str());
      ImGui::TableSetColumnIndex(4);
      ImGui::Text("%.2f", s.cgpa);

      ImGui::TableSetColumnIndex(5);
      if (ImGui::SmallButton(("Edit##" + to_string(s.id)).c_str())) {
        edit_student_copy = s;
        show_edit_modal = true;
      }
      ImGui::SameLine();
      if (ImGui::SmallButton(("Del##" + to_string(s.id)).c_str())) {
        sms.deleteStudent(s.id);
        need_refresh = true;
      }
    }
    ImGui::EndTable();
  }

  // Add Student Modal
  if (ImGui::BeginPopupModal("Add Student Modal", NULL,
                             ImGuiWindowFlags_AlwaysAutoResize)) {
    ImGui::InputText("Name", add_name, IM_ARRAYSIZE(add_name));
    ImGui::InputInt("Age", &add_age);
    ImGui::InputText("Department", add_dept, IM_ARRAYSIZE(add_dept));
    ImGui::InputFloat("CGPA", &add_cgpa, 0.1f, 1.0f, "%.2f");

    if (ImGui::Button("Save", ImVec2(120, 0))) {
      sms.addStudent(add_name, add_age, add_dept, add_cgpa);
      // Reset
      add_name[0] = 0;
      add_age = 0;
      add_dept[0] = 0;
      add_cgpa = 0;
      need_refresh = true;
      ImGui::CloseCurrentPopup();
    }
    ImGui::SetItemDefaultFocus();
    ImGui::SameLine();
    if (ImGui::Button("Cancel", ImVec2(120, 0))) {
      ImGui::CloseCurrentPopup();
    }
    ImGui::EndPopup();
  }

  // Edit Student Modal
  if (show_edit_modal) {
    ImGui::OpenPopup("Edit Student");
    show_edit_modal = false; // logic to open once
  }
  if (ImGui::BeginPopupModal("Edit Student", NULL,
                             ImGuiWindowFlags_AlwaysAutoResize)) {
    ImGui::Text("Editing ID: %d", edit_student_copy.id);

    // Using temporary buffers for the inputs
    // Note: In a real app we'd map string to char* better, here doing simple
    // copy
    static char e_name[128];
    static char e_dept[64];
    static bool init = true;
    if (init) {
      strcpy(e_name, edit_student_copy.name.c_str());
      strcpy(e_dept, edit_student_copy.dept.c_str());
      init = false;
    }

    ImGui::InputText("Name", e_name, IM_ARRAYSIZE(e_name));
    ImGui::InputInt("Age", &edit_student_copy.age);
    ImGui::InputText("Department", e_dept, IM_ARRAYSIZE(e_dept));
    ImGui::InputFloat("CGPA", &edit_student_copy.cgpa, 0.1f, 1.0f, "%.2f");

    if (ImGui::Button("Update", ImVec2(120, 0))) {
      sms.updateStudent(edit_student_copy.id, e_name, edit_student_copy.age,
                        e_dept, edit_student_copy.cgpa);
      need_refresh = true;
      init = true;
      ImGui::CloseCurrentPopup();
    }
    ImGui::SameLine();
    if (ImGui::Button("Cancel", ImVec2(120, 0))) {
      init = true;
      ImGui::CloseCurrentPopup();
    }
    ImGui::EndPopup();
  }
}

int main(int, char **) {
  // Setup window
  glfwSetErrorCallback(glfw_error_callback);
  if (!glfwInit())
    return 1;

  // GL 3.2 + GLSL 150
  const char *glsl_version = "#version 150";
  glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 2);
  glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE); // 3.2+ only
  glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE); // Required on Mac

  // Create window with graphics context
  GLFWwindow *window = glfwCreateWindow(
      1280, 720, "SRMS - Student Record Management System", NULL, NULL);
  if (window == NULL)
    return 1;
  glfwMakeContextCurrent(window);
  glfwSwapInterval(1); // Enable vsync

  // Setup Dear ImGui context
  IMGUI_CHECKVERSION();
  ImGui::CreateContext();
  ImGuiIO &io = ImGui::GetIO();
  (void)io;

  // Setup Dear ImGui style
  ImGui::StyleColorsDark();

  // Setup Platform/Renderer backends
  ImGui_ImplGlfw_InitForOpenGL(window, true);
  ImGui_ImplOpenGL3_Init(glsl_version);

  // Main loop
  while (!glfwWindowShouldClose(window)) {
    glfwPollEvents();

    // Start the Dear ImGui frame
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();

    // Window covering the whole screen
    ImGui::SetNextWindowPos(ImVec2(0, 0));
    ImGui::SetNextWindowSize(io.DisplaySize);
    ImGui::Begin("Main", NULL,
                 ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
                     ImGuiWindowFlags_NoResize |
                     ImGuiWindowFlags_NoSavedSettings);

    RenderDashboard();

    ImGui::End();

    // Rendering
    ImGui::Render();
    int display_w, display_h;
    glfwGetFramebufferSize(window, &display_w, &display_h);
    glViewport(0, 0, display_w, display_h);
    glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

    glfwSwapBuffers(window);
  }

  // Cleanup
  ImGui_ImplOpenGL3_Shutdown();
  ImGui_ImplGlfw_Shutdown();
  ImGui::DestroyContext();

  glfwDestroyWindow(window);
  glfwTerminate();

  return 0;
}
