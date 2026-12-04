
add_executable(Launcher
    include/Volcano/Launcher/Common.h
    include/Volcano/Launcher/Config.h.in
    include/Volcano/Launcher/Gameplay.h
    include/Volcano/Launcher/Window.h
    src/Volcano/Launcher/Gameplay.cpp
    src/Volcano/Launcher/Window.cpp
    src/Volcano/Launcher/Main.cpp
)

configure_file(
    include/Volcano/Launcher/Config.h.in
    include/Volcano/Launcher/Config.h
)

set_target_properties(Launcher PROPERTIES OUTPUT_NAME VolcanoLauncher)

target_include_directories(Launcher PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_BINARY_DIR}/include
)

target_link_libraries(Launcher PRIVATE World Graphics Physics Support)

volcano_setup_target(Launcher)

if(BUILD_TESTING)
    find_package(GTest CONFIG REQUIRED)
    add_executable(LauncherTests
        include/Volcano/Launcher/Gameplay.h
        include/Volcano/Launcher/Window.h
        src/Volcano/Launcher/Gameplay.cpp
        src/Volcano/Launcher/Window.cpp
        tests/WindowTest.cpp
    )
    target_include_directories(LauncherTests PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
        ${CMAKE_CURRENT_BINARY_DIR}/include
    )
    target_link_libraries(LauncherTests PRIVATE World Graphics Physics Support GTest::gtest_main)
    include(GoogleTest)
    gtest_discover_tests(LauncherTests)
endif()
