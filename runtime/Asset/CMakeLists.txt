add_library(Asset STATIC
    include/Volcano/Asset/Reader.h
    src/Volcano/Asset/Reader.cpp
)

target_include_directories(Asset PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(Asset PUBLIC Base)
volcano_setup_target(Asset)
set_target_properties(Asset PROPERTIES OUTPUT_NAME VolcanoAsset)

if(BUILD_TESTING)
    find_package(GTest CONFIG REQUIRED)
    add_executable(AssetTests tests/ReaderTest.cpp)
    target_link_libraries(AssetTests PRIVATE Asset GTest::gtest_main)
    include(GoogleTest)
    gtest_discover_tests(AssetTests)
endif()
