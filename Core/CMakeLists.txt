cmake_minimum_required(VERSION 3.20)
project(FalkanaCore LANGUAGES CXX)

add_library(falkana_core STATIC Gd22SimulationPipeline.cpp Gd22StepPlan.cpp SimulationClock.cpp PlayerMotionKernel.cpp Gd22GroundJumpEligibility.cpp ObjectCollision.cpp CollisionPass.cpp TriggerDispatcher.cpp PortalTransition.cpp ObjectSectionIndex.cpp Gd22VelocityQuantization.cpp)
target_include_directories(falkana_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/../EngineAdapter
    ${CMAKE_CURRENT_SOURCE_DIR}/../Mods/API
)
target_compile_features(falkana_core PUBLIC cxx_std_20)

enable_testing()
add_executable(falkana_core_tests tests/core_tests.cpp)
target_link_libraries(falkana_core_tests PRIVATE falkana_core)
add_test(NAME falkana_core_tests COMMAND falkana_core_tests)

add_executable(gd22_step_plan_tests tests/gd22_step_plan_tests.cpp)
target_link_libraries(gd22_step_plan_tests PRIVATE falkana_core)
add_test(NAME gd22_step_plan_tests COMMAND gd22_step_plan_tests)

add_executable(gd22_pipeline_tests tests/gd22_pipeline_tests.cpp)
target_link_libraries(gd22_pipeline_tests PRIVATE falkana_core)
add_test(NAME gd22_pipeline_tests COMMAND gd22_pipeline_tests)

add_executable(gd22_ground_jump_tests tests/gd22_ground_jump_tests.cpp)
target_link_libraries(gd22_ground_jump_tests PRIVATE falkana_core)
add_test(NAME gd22_ground_jump_tests COMMAND gd22_ground_jump_tests)

add_executable(object_section_index_tests tests/object_section_index_tests.cpp)
target_link_libraries(object_section_index_tests PRIVATE falkana_core)
add_test(NAME object_section_index_tests COMMAND object_section_index_tests)

add_executable(gd22_velocity_quantization_tests tests/gd22_velocity_quantization_tests.cpp)
target_link_libraries(gd22_velocity_quantization_tests PRIVATE falkana_core)
add_test(NAME gd22_velocity_quantization_tests COMMAND gd22_velocity_quantization_tests)
