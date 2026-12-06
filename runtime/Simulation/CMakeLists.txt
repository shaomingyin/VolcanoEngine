add_library(Simulation STATIC
    include/Volcano/Simulation/Common.h
    include/Volcano/Simulation/Gameplay.h
    include/Volcano/Simulation/Input.h
    include/Volcano/Simulation/ScenePhysics.h
    src/Volcano/Simulation/Gameplay.cpp
    src/Volcano/Simulation/Input.cpp
    src/Volcano/Simulation/ScenePhysics.cpp
)

find_package(Qt6 REQUIRED COMPONENTS Core Qml)
target_include_directories(Simulation PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(Simulation PUBLIC Base World Physics Qt6::Core Qt6::Qml)
volcano_setup_target(Simulation)
set_target_properties(Simulation PROPERTIES OUTPUT_NAME VolcanoSimulation)

if(BUILD_TESTING)
    find_package(GTest CONFIG REQUIRED)
    add_executable(SimulationTests
        tests/InputTest.cpp
        tests/ScenePhysicsTest.cpp
    )
    target_link_libraries(SimulationTests PRIVATE Simulation GTest::gtest_main)
    include(GoogleTest)
    gtest_discover_tests(SimulationTests)
endif()
