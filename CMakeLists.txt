cmake_minimum_required(VERSION 3.21)
project(JewelMatch VERSION 1.5.6 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)
find_package(Qt6 6.5 REQUIRED COMPONENTS Core Gui Widgets)
add_library(JewelAnnouncer STATIC src/announcer.cpp src/announcer.h)
target_link_libraries(JewelAnnouncer PUBLIC Qt6::Widgets)
set(JEWEL_VIEW src/gameview.cpp src/spaceart.cpp src/spaceart.h)
qt_add_executable(JewelMatch WIN32
    src/main.cpp
    src/game.cpp
    ${JEWEL_VIEW}
    src/board.cpp
    src/game.h
    src/seqlist.h
    src/bitset.h
    src/queue.h
    src/stack.h
)
target_link_libraries(JewelMatch PRIVATE JewelAnnouncer)
include(GNUInstallDirs)
install(TARGETS JewelMatch BUNDLE DESTINATION . RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
qt_generate_deploy_app_script(TARGET JewelMatch OUTPUT_SCRIPT deploy_script NO_UNSUPPORTED_PLATFORM_ERROR)
install(SCRIPT ${deploy_script})

option(JEWEL_TURN_TESTS "Build isolated turn tests" OFF)
if(JEWEL_TURN_TESTS)
    enable_testing()
    add_executable(StructureTest tests/structures.cpp)
    target_include_directories(StructureTest PRIVATE src)
    add_test(NAME structure_containers COMMAND StructureTest)
    add_executable(GameplayTest tests/gameplay.cpp src/game.cpp ${JEWEL_VIEW} src/board.cpp)
    target_include_directories(GameplayTest PRIVATE src)
    target_link_libraries(GameplayTest PRIVATE JewelAnnouncer)
    target_compile_definitions(GameplayTest PRIVATE JEWEL_GAMEPLAY_TEST)
    foreach(scenario IN ITEMS rollback boundaries nonadjacent restart undo_capacity lines intersection cascade journey wall progress victory retry transition)
        add_test(NAME gameplay_${scenario} COMMAND GameplayTest ${scenario} -platform offscreen)
        set_tests_properties(gameplay_${scenario} PROPERTIES TIMEOUT 20)
    endforeach()

    add_executable(TurnBoardTest tests/turn_board.cpp src/game.cpp ${JEWEL_VIEW} src/board.cpp)
    target_include_directories(TurnBoardTest PRIVATE src)
    target_link_libraries(TurnBoardTest PRIVATE JewelAnnouncer)
    add_test(NAME turn_board COMMAND TurnBoardTest -platform offscreen)
    set_tests_properties(turn_board PROPERTIES TIMEOUT 20)
    add_executable(GameViewTest tests/ui.cpp src/game.cpp ${JEWEL_VIEW} src/board.cpp)
    target_include_directories(GameViewTest PRIVATE src)
    target_link_libraries(GameViewTest PRIVATE JewelAnnouncer)
    add_test(NAME game_view COMMAND GameViewTest -platform offscreen)
    set_tests_properties(game_view PROPERTIES TIMEOUT 20)
    add_executable(TurnTest tests/turn.cpp src/game.cpp ${JEWEL_VIEW})
    target_include_directories(TurnTest PRIVATE src)
    target_link_libraries(TurnTest PRIVATE JewelAnnouncer)
    foreach(scenario IN ITEMS stack bounds rollback cascade limit shuffle history input)
        add_test(NAME turn_${scenario} COMMAND TurnTest ${scenario} -platform offscreen)
        set_tests_properties(turn_${scenario} PROPERTIES TIMEOUT 15)
    endforeach()
endif()
