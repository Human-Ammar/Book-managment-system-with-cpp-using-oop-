cmake_minimum_required(VERSION 3.16)
project(Bookshop CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})

include_directories(include)

# Console version (no dependencies)
add_executable(bookshop src/main.cpp)

# GUI version (Qt 6, or Qt 5 as a fallback)
find_package(QT NAMES Qt6 Qt5 COMPONENTS Widgets)
if(QT_FOUND)
  find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)
  add_executable(bookshop_gui src/gui_main.cpp src/MainWindow.cpp)
  target_link_libraries(bookshop_gui PRIVATE Qt${QT_VERSION_MAJOR}::Widgets)
else()
  message(WARNING "Qt not found - only the console version will be built")
endif()
