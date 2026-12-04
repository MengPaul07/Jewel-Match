cmake_minimum_required(VERSION 3.21)
project(JewelMatch VERSION 0.1.0 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)
find_package(Qt6 6.5 REQUIRED COMPONENTS Core Gui Widgets)
qt_add_executable(JewelMatch WIN32
    src/main.cpp
    src/game.cpp
    src/game.h
    src/queue.h
    src/stack.h
)
target_link_libraries(JewelMatch PRIVATE Qt6::Core Qt6::Gui Qt6::Widgets)
include(GNUInstallDirs)
install(TARGETS JewelMatch BUNDLE DESTINATION . RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
qt_generate_deploy_app_script(TARGET JewelMatch OUTPUT_SCRIPT deploy_script NO_UNSUPPORTED_PLATFORM_ERROR)
install(SCRIPT ${deploy_script})
