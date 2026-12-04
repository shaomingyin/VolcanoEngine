add_library(Support STATIC
    include/Volcano/Support/Common.h
    include/Volcano/Support/Input.h
    include/Volcano/Support/ScenePhysics.h
    include/Volcano/Support/SceneView.h
    src/Volcano/Support/Input.cpp
    src/Volcano/Support/ScenePhysics.cpp
    src/Volcano/Support/SceneView.cpp
)

find_package(Qt6 REQUIRED COMPONENTS Core Gui)
target_include_directories(Support PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(Support PUBLIC Base World Physics Graphics Qt6::Core Qt6::Gui)
volcano_setup_target(Support)
set_target_properties(Support PROPERTIES OUTPUT_NAME VolcanoSupport)

if(BUILD_TESTING)
    find_package(Qt6 REQUIRED COMPONENTS Qml)
    find_package(GTest CONFIG REQUIRED)
    add_executable(SupportTests
        tests/InputTest.cpp
        tests/ScenePhysicsTest.cpp
    )
    target_link_libraries(SupportTests PRIVATE Support Qt6::Qml GTest::gtest_main)
    include(GoogleTest)
    gtest_discover_tests(SupportTests)
endif()
