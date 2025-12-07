# Makefile for SRMS GUI

# Compiler and Flags
CXX = g++
# Obj-C++ needs -fobjc-arc usually, or at least handling for the mm files
CXXFLAGS = -std=c++11 -fobjc-arc -I./imgui -I./imgui/backends -g -Wall -Wformat

# Frameworks for Metal/Cocoa
LIBS = -framework Metal -framework MetalKit -framework Cocoa -framework IOKit -framework QuartzCore -framework GameController

# Sources
SOURCES = main_gui.mm SRMS_Core.cpp
SOURCES += imgui/imgui.cpp imgui/imgui_demo.cpp imgui/imgui_draw.cpp imgui/imgui_tables.cpp imgui/imgui_widgets.cpp
SOURCES += imgui/backends/imgui_impl_metal.mm imgui/backends/imgui_impl_osx.mm

# Output
EXE = srms_gui

# Rules
$(EXE): $(SOURCES)
	$(CXX) $(CXXFLAGS) -o $@ $^ $(LIBS)

clean:
	rm -f $(EXE)
