# Core
add_subdirectory(Core)
add_subdirectory(ConfigCore)
add_subdirectory(BuildCore)
add_subdirectory(CompilerCore)

# Implementations
add_subdirectory(Planner)
add_subdirectory(LuaConfig)
add_subdirectory(LuaToolchain)
add_subdirectory(ProjectBuilder)
add_subdirectory(ProjectCompiler)

# App
add_subdirectory(App)
add_subdirectory(BuildApp)


# Executables
add_subdirectory(CLI)