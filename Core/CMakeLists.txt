add_library(falkana_core STATIC
    SimulationClock.cpp
)

target_include_directories(falkana_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/../EngineAdapter
    ${CMAKE_CURRENT_SOURCE_DIR}/../Mods/API
)

target_compile_features(falkana_core PUBLIC cxx_std_20)
