add_library(Local STATIC
    include/Volcano/Local/Common.h
    include/Volcano/Local/SceneView.h
    src/Volcano/Local/SceneView.cpp
)

find_package(Qt6 REQUIRED COMPONENTS Core Gui)
target_include_directories(Local PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(Local PUBLIC Base World Graphics Qt6::Core Qt6::Gui)
volcano_setup_target(Local)
set_target_properties(Local PROPERTIES OUTPUT_NAME VolcanoLocal)
