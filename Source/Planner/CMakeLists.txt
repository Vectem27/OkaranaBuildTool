add_library(Planner STATIC 
    "Private/PlannerCacheManager.cpp"
)


target_include_directories(Planner
    PUBLIC Public
    PRIVATE Private
)

set(LIBS_DIR ${CMAKE_SOURCE_DIR}/ThirdParty)
set(LUA_DIR ${LIBS_DIR}/lua-5.4.8)

# Sol2 (Include only)
set(SOL2_DIR ${LIBS_DIR}/sol2)
set(SOL2_INC_DIR ${SOL2_DIR}/include)

# Crypto
set(CRYPTO_DIR ${LIBS_DIR}/Crypto)

# Json
set(JSON_DIR ${LIBS_DIR}/nlohmann_json)

target_include_directories(Planner SYSTEM PUBLIC ${SOL2_INC_DIR})
target_include_directories(Planner SYSTEM PUBLIC ${LUA_DIR}/src)
target_include_directories(Planner SYSTEM PUBLIC ${CRYPTO_DIR})
target_include_directories(Planner SYSTEM PUBLIC ${JSON_DIR})

target_link_libraries(Planner PRIVATE lua)

target_link_libraries(Planner PUBLIC Core  ConfigCore CompilerCore LuaToolchain)