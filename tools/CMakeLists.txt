
add_subdirectory(Launcher)
add_subdirectory(Server)
#add_subdirectory(ModelCompiler)
option(VOLCANO_EDITOR "Build the Qt Creator editor plugin" ON)
if(VOLCANO_EDITOR)
    add_subdirectory(Editor)
endif()
