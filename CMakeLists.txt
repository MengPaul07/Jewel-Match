cmake_minimum_required(VERSION 3.21)
project(JewelMatch VERSION 1.0.1 LANGUAGES CXX)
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
    src/gameview.cpp
    src/board.cpp
    src/game.h
    src/queue.h
    src/stack.h
)
target_link_libraries(JewelMatch PRIVATE Qt6::Core Qt6::Gui Qt6::Widgets)
include(GNUInstallDirs)
install(TARGETS JewelMatch BUNDLE DESTINATION . RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
qt_generate_deploy_app_script(TARGET JewelMatch OUTPUT_SCRIPT deploy_script NO_UNSUPPORTED_PLATFORM_ERROR)
install(SCRIPT ${deploy_script})

option(JEWEL_TURN_TESTS "Build isolated turn tests" OFF)
if(JEWEL_TURN_TESTS)
    enable_testing()
    add_executable(GameplayTest tests/gameplay.cpp src/game.cpp src/gameview.cpp src/board.cpp)
    target_include_directories(GameplayTest PRIVATE src)
    target_link_libraries(GameplayTest PRIVATE Qt6::Widgets)
    target_compile_definitions(GameplayTest PRIVATE JEWEL_GAMEPLAY_TEST)
    foreach(scenario IN ITEMS rollback boundaries nonadjacent restart undo_capacity lines intersection cascade)
        add_test(NAME gameplay_${scenario} COMMAND GameplayTest ${scenario} -platform offscreen)
        set_tests_properties(gameplay_${scenario} PROPERTIES TIMEOUT 20)
    endforeach()

    add_executable(TurnBoardTest tests/turn_board.cpp src/game.cpp src/gameview.cpp src/board.cpp)
    target_include_directories(TurnBoardTest PRIVATE src)
    target_link_libraries(TurnBoardTest PRIVATE Qt6::Widgets)
    add_test(NAME turn_board COMMAND TurnBoardTest -platform offscreen)
    set_tests_properties(turn_board PROPERTIES TIMEOUT 20)
    add_executable(GameViewTest tests/ui.cpp src/game.cpp src/gameview.cpp src/board.cpp)
    target_include_directories(GameViewTest PRIVATE src)
    target_link_libraries(GameViewTest PRIVATE Qt6::Widgets)
    add_test(NAME game_view COMMAND GameViewTest -platform offscreen)
    set_tests_properties(game_view PROPERTIES TIMEOUT 20)
    add_executable(TurnTest tests/turn.cpp src/game.cpp src/gameview.cpp)
    target_include_directories(TurnTest PRIVATE src)
    target_link_libraries(TurnTest PRIVATE Qt6::Widgets)
    foreach(scenario IN ITEMS stack bounds rollback cascade limit shuffle history input)
        add_test(NAME turn_${scenario} COMMAND TurnTest ${scenario} -platform offscreen)
        set_tests_properties(turn_${scenario} PROPERTIES TIMEOUT 15)
    endforeach()
endif()
