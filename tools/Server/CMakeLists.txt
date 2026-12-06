add_executable(Server
    include/Volcano/Server/Common.h
    include/Volcano/Server/Config.h.in
    include/Volcano/Server/Server.h
    src/Volcano/Server/Server.cpp
    src/Volcano/Server/Main.cpp
)

configure_file(
    include/Volcano/Server/Config.h.in
    include/Volcano/Server/Config.h
)

set_target_properties(Server PROPERTIES OUTPUT_NAME VolcanoServer)

target_include_directories(Server PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_BINARY_DIR}/include
)

target_link_libraries(Server PRIVATE World Physics Simulation)

volcano_setup_target(Server)
