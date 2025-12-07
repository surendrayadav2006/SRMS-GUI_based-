#import <Cocoa/Cocoa.h>
#import <Foundation/Foundation.h>
#import <Metal/Metal.h>
#import <MetalKit/MetalKit.h>

#include "imgui.h"
#include "imgui_impl_metal.h"
#include "imgui_impl_osx.h"

#include "SRMS.h"
#include <string>

using namespace std;

// ======================== APPLICATION LOGIC ========================

// Global Application State
StudentManagementSystem sms;

// Login State
bool is_logged_in = false;
char login_user[128] = "";
char login_pass[128] = "";
char login_error[128] = "";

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

// State for "Topper"
bool show_topper_modal = false;
Student topper_student;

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

void RenderLogin() {
  // Center the Login Window
  ImGuiIO &io = ImGui::GetIO();
  ImGui::SetNextWindowPos(
      ImVec2(io.DisplaySize.x * 0.5f, io.DisplaySize.y * 0.5f),
      ImGuiCond_Always, ImVec2(0.5f, 0.5f));
  ImGui::SetNextWindowSize(ImVec2(400, 300));

  ImGui::Begin("Login", NULL,
               ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove);

  ImGui::SetWindowFontScale(1.5f);
  ImGui::Text("SRMS Login");
  ImGui::SetWindowFontScale(1.0f);
  ImGui::Separator();
  ImGui::Spacing();

  ImGui::Text("Username:");
  ImGui::InputText("##user", login_user, IM_ARRAYSIZE(login_user));

  ImGui::Text("Password:");
  ImGui::InputText("##pass", login_pass, IM_ARRAYSIZE(login_pass),
                   ImGuiInputTextFlags_Password);

  ImGui::Spacing();
  ImGui::Separator();

  if (ImGui::Button("Login", ImVec2(120, 40))) {
    if (string(login_user) == "admin" && string(login_pass) == "admin123") {
      is_logged_in = true;
      need_refresh = true;
    } else {
      strcpy(login_error, "Invalid Credentials!");
    }
  }

  if (strlen(login_error) > 0) {
    ImGui::TextColored(ImVec4(1, 0, 0, 1), "%s", login_error);
  }

  ImGui::End();
}

void RenderDashboard() {
  // Full screen window for dashboard
  ImGui::SetNextWindowPos(ImVec2(0, 0));
  ImGuiIO &io = ImGui::GetIO();
  ImGui::SetNextWindowSize(io.DisplaySize);

  // Main Window with Menu Bar
  ImGui::Begin("Main", NULL,
               ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
                   ImGuiWindowFlags_NoResize | ImGuiWindowFlags_MenuBar);

  // Flag to handle popup opening cleanly from any context (Menu or Button)
  static bool open_add_popup = false;

  // ================== MENU BAR ==================
  if (ImGui::BeginMenuBar()) {
    if (ImGui::BeginMenu("File")) {
      if (ImGui::MenuItem("Logout")) {
        is_logged_in = false;
      }
      ImGui::EndMenu();
    }
    if (ImGui::BeginMenu("Students")) {
      if (ImGui::MenuItem("Add New")) {
        open_add_popup = true;
      }
      ImGui::Separator();
      if (ImGui::MenuItem("Undo Last Delete")) {
        if (sms.undoLastDelete())
          need_refresh = true;
      }
      ImGui::EndMenu();
    }
    if (ImGui::BeginMenu("View")) {
      if (ImGui::MenuItem("Sort by ID")) {
        sms.sortById();
        need_refresh = true;
      }
      if (ImGui::MenuItem("Sort by Name")) {
        sms.sortByName();
        need_refresh = true;
      }
      if (ImGui::MenuItem("Sort by CGPA")) {
        sms.sortByCgpa();
        need_refresh = true;
      }
      ImGui::Separator();
      if (ImGui::MenuItem("Show Topper")) {
        Student *t = sms.getTopStudent();
        if (t) {
          topper_student = *t;
          show_topper_modal = true;
        }
      }
      ImGui::EndMenu();
    }
    ImGui::EndMenuBar();
  }

  ImGui::Text("SRMS Dashboard");
  ImGui::SameLine();
  ImGui::TextColored(ImVec4(0.5, 0.5, 0.5, 1), "| Total Records: %lu",
                     sms.students.size());

  ImGui::Separator();

  // ================== SEARCH BAR ==================
  ImGui::Text("Search:");
  ImGui::SameLine();
  if (ImGui::InputText("##search", search_query, IM_ARRAYSIZE(search_query))) {
    if (strlen(search_query) > 0)
      search_mode = 2; // Default to name
    else
      search_mode = 0;
    RefreshList();
  }
  ImGui::SameLine();
  if (ImGui::Button("Clear")) {
    search_query[0] = 0;
    search_mode = 0;
    RefreshList();
    printf("Search cleared.\n");
  }

  // ================== DASHBOARD ACTIONS ==================
  ImGui::SameLine();
  if (ImGui::Button("Add Student")) {
    open_add_popup = true;
  }

  // Handle the Popup Trigger outside of any nested UI elements
  if (open_add_popup) {
    ImGui::OpenPopup("Add Student Modal");
    printf("Opening Add Student Modal...\n");
    open_add_popup = false;
  }

  // ================== TABLE ==================
  if (ImGui::BeginTable("StudentsTable", 6,
                        ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg |
                            ImGuiTableFlags_Resizable |
                            ImGuiTableFlags_ScrollY)) {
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

  // ================== MODALS ==================

  // Add Student Modal
  if (ImGui::BeginPopupModal("Add Student Modal", NULL,
                             ImGuiWindowFlags_AlwaysAutoResize)) {
    static char add_error[128] = "";

    ImGui::Text("Enter New Details:");
    ImGui::Separator();

    ImGui::InputText("Name", add_name, IM_ARRAYSIZE(add_name));
    ImGui::InputInt("Age", &add_age);
    ImGui::InputText("Department", add_dept, IM_ARRAYSIZE(add_dept));
    ImGui::InputFloat("CGPA", &add_cgpa, 0.1f, 1.0f, "%.2f");

    if (strlen(add_error) > 0) {
      ImGui::TextColored(ImVec4(1, 0, 0, 1), "%s", add_error);
    }

    ImGui::Separator();
    if (ImGui::Button("Save", ImVec2(120, 0))) {
      if (add_cgpa < 0.0f || add_cgpa > 10.0f) {
        strcpy(add_error, "Error: CGPA must be 0-10!");
      } else {
        printf("Saving student: %s, %d, %s, %f\n", add_name, add_age, add_dept,
               add_cgpa);
        sms.addStudent(add_name, add_age, add_dept, add_cgpa);
        // Reset
        add_name[0] = 0;
        add_age = 0;
        add_dept[0] = 0;
        add_cgpa = 0;
        add_error[0] = 0;
        need_refresh = true;
        ImGui::CloseCurrentPopup();
      }
    }
    ImGui::SetItemDefaultFocus();
    ImGui::SameLine();
    if (ImGui::Button("Cancel", ImVec2(120, 0))) {
      add_error[0] = 0; // Clear error on cancel
      ImGui::CloseCurrentPopup();
    }
    ImGui::EndPopup();
  }

  // Edit Student Modal
  if (show_edit_modal) {
    ImGui::OpenPopup("Edit Student");
    show_edit_modal = false;
  }
  if (ImGui::BeginPopupModal("Edit Student", NULL,
                             ImGuiWindowFlags_AlwaysAutoResize)) {
    ImGui::Text("Editing ID: %d", edit_student_copy.id);

    static char e_name[128];
    static char e_dept[64];
    static bool init = true;
    static float temp_cgpa = 0.0f;
    static char edit_error[128] = "";

    if (init) {
      strcpy(e_name, edit_student_copy.name.c_str());
      strcpy(e_dept, edit_student_copy.dept.c_str());
      temp_cgpa = (float)edit_student_copy.cgpa;
      edit_error[0] = 0; // Clear error on init
      init = false;
    }

    ImGui::InputText("Name", e_name, IM_ARRAYSIZE(e_name));
    ImGui::InputInt("Age", &edit_student_copy.age);
    ImGui::InputText("Department", e_dept, IM_ARRAYSIZE(e_dept));
    ImGui::InputFloat("CGPA", &temp_cgpa, 0.1f, 1.0f, "%.2f");
    edit_student_copy.cgpa = (double)temp_cgpa;

    if (strlen(edit_error) > 0) {
      ImGui::TextColored(ImVec4(1, 0, 0, 1), "%s", edit_error);
    }

    if (ImGui::Button("Update", ImVec2(120, 0))) {
      if (temp_cgpa < 0.0f || temp_cgpa > 10.0f) {
        strcpy(edit_error, "Error: CGPA must be 0-10!");
      } else {
        sms.updateStudent(edit_student_copy.id, e_name, edit_student_copy.age,
                          e_dept, edit_student_copy.cgpa);
        need_refresh = true;
        init = true;
        ImGui::CloseCurrentPopup();
      }
    }
    ImGui::SameLine();
    if (ImGui::Button("Cancel", ImVec2(120, 0))) {
      init = true;
      ImGui::CloseCurrentPopup();
    }
    ImGui::EndPopup();
  }

  // Topper Modal
  if (show_topper_modal) {
    ImGui::OpenPopup("Topper Student");
    show_topper_modal = false;
  }
  if (ImGui::BeginPopupModal("Topper Student", NULL,
                             ImGuiWindowFlags_AlwaysAutoResize)) {
    ImGui::TextColored(ImVec4(1, 1, 0, 1), "⭐ TOP PERFORMER ⭐");
    ImGui::Separator();
    ImGui::Text("ID: %d", topper_student.id);
    ImGui::Text("Name: %s", topper_student.name.c_str());
    ImGui::Text("Department: %s", topper_student.dept.c_str());
    ImGui::Text("CGPA: %.2f", topper_student.cgpa);
    ImGui::Separator();
    if (ImGui::Button("Close", ImVec2(120, 0))) {
      ImGui::CloseCurrentPopup();
    }
    ImGui::EndPopup();
  }

  ImGui::End();
}

// ======================== MACOS BOILERPLATE ========================

@interface AppViewController
    : NSViewController <NSWindowDelegate, MTKViewDelegate>
@property(nonatomic, readonly) MTKView *mtkView;
@property(nonatomic, strong) id<MTLDevice> device;
@property(nonatomic, strong) id<MTLCommandQueue> commandQueue;
@end

@implementation AppViewController

- (instancetype)initWithNibName:(nullable NSString *)nibNameOrNil
                         bundle:(nullable NSBundle *)nibBundleOrNil {
  self = [super initWithNibName:nibNameOrNil bundle:nibBundleOrNil];

  _device = MTLCreateSystemDefaultDevice();
  _commandQueue = [_device newCommandQueue];

  if (!self.device) {
    abort();
  }

  // Setup Dear ImGui context
  IMGUI_CHECKVERSION();
  ImGui::CreateContext();
  ImGuiIO &io = ImGui::GetIO();
  (void)io;
  io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

  // Setup Dear ImGui style
  ImGui::StyleColorsDark();

  // Setup Renderer backend
  ImGui_ImplMetal_Init(_device);

  return self;
}

- (MTKView *)mtkView {
  return (MTKView *)self.view;
}

- (void)loadView {
  self.view = [[MTKView alloc] initWithFrame:CGRectMake(0, 0, 1200, 800)];
}

- (void)viewDidLoad {
  [super viewDidLoad];
  self.mtkView.device = self.device;
  self.mtkView.delegate = self;
  ImGui_ImplOSX_Init(self.view);
  [NSApp activateIgnoringOtherApps:YES];
}

- (void)drawInMTKView:(MTKView *)view {
  ImGuiIO &io = ImGui::GetIO();
  io.DisplaySize.x = view.bounds.size.width;
  io.DisplaySize.y = view.bounds.size.height;

  CGFloat framebufferScale = view.window.screen.backingScaleFactor
                                 ?: NSScreen.mainScreen.backingScaleFactor;
  io.DisplayFramebufferScale = ImVec2(framebufferScale, framebufferScale);

  id<MTLCommandBuffer> commandBuffer = [self.commandQueue commandBuffer];

  MTLRenderPassDescriptor *renderPassDescriptor =
      view.currentRenderPassDescriptor;
  if (renderPassDescriptor == nil) {
    [commandBuffer commit];
    return;
  }

  ImGui_ImplMetal_NewFrame(renderPassDescriptor);
  ImGui_ImplOSX_NewFrame(view);
  ImGui::NewFrame();

  // CALL LOGIC BASED ON LOGIN STATE
  if (!is_logged_in) {
    RenderLogin();
  } else {
    RenderDashboard();
  }

  // Rendering
  ImGui::Render();
  ImDrawData *draw_data = ImGui::GetDrawData();

  renderPassDescriptor.colorAttachments[0].clearColor =
      MTLClearColorMake(0.1, 0.1, 0.1, 1.0); // Dark Gray Background
  id<MTLRenderCommandEncoder> renderEncoder =
      [commandBuffer renderCommandEncoderWithDescriptor:renderPassDescriptor];
  [renderEncoder pushDebugGroup:@"Dear ImGui rendering"];
  ImGui_ImplMetal_RenderDrawData(draw_data, commandBuffer, renderEncoder);
  [renderEncoder popDebugGroup];
  [renderEncoder endEncoding];

  [commandBuffer presentDrawable:view.currentDrawable];
  [commandBuffer commit];
}

- (void)mtkView:(MTKView *)view drawableSizeWillChange:(CGSize)size {
}

- (void)viewWillAppear {
  [super viewWillAppear];
  self.view.window.delegate = self;
}

- (void)windowWillClose:(NSNotification *)notification {
  ImGui_ImplMetal_Shutdown();
  ImGui_ImplOSX_Shutdown();
  ImGui::DestroyContext();
}
@end

@interface AppDelegate : NSObject <NSApplicationDelegate>
@property(nonatomic, strong) NSWindow *window;
@end

@implementation AppDelegate
- (BOOL)applicationShouldTerminateAfterLastWindowClosed:
    (NSApplication *)sender {
  return YES;
}

- (instancetype)init {
  if (self = [super init]) {
    NSViewController *rootViewController =
        [[AppViewController alloc] initWithNibName:nil bundle:nil];
    self.window =
        [[NSWindow alloc] initWithContentRect:NSZeroRect
                                    styleMask:NSWindowStyleMaskTitled |
                                              NSWindowStyleMaskClosable |
                                              NSWindowStyleMaskResizable |
                                              NSWindowStyleMaskMiniaturizable
                                      backing:NSBackingStoreBuffered
                                        defer:NO];
    self.window.contentViewController = rootViewController;
    self.window.title = @"SRMS - Student Record Management System";
    [self.window center];
    [self.window makeKeyAndOrderFront:self];
  }
  return self;
}
@end

int main(int, const char **) {
  @autoreleasepool {
    [NSApplication sharedApplication];
    [NSApp setActivationPolicy:NSApplicationActivationPolicyRegular];
    AppDelegate *appDelegate = [[AppDelegate alloc] init];
    [NSApp setDelegate:appDelegate];
    [NSApp activateIgnoringOtherApps:YES];
    [NSApp run];
  }
  return 0;
}
