cmake_minimum_required(VERSION 3.16)
project(FalkanaGameplayCore LANGUAGES CXX)

# Runtime scheduling: persistent worker pool; caller participates in parallel batches.

add_library(falkana_gameplay STATIC
  src/runtime/worker_pool.cpp
  src/gameplay/motion_depth_pipeline.cpp
  src/gameplay/simulation_tick_scheduler.cpp
  src/gameplay/physics.cpp
  src/gameplay/collision_pipeline.cpp
  src/gameplay/collision_dispatch.cpp
  src/gameplay/game_object_section_index.cpp
  src/gameplay/player_pre_collision.cpp
  src/gameplay/player_collision_motion.cpp
  src/gameplay/player_update.cpp
  src/gameplay/player_move_delta.cpp
  src/gameplay/player_movement_damping.cpp
  src/gameplay/player_velocity_step.cpp
  src/gameplay/player_velocity_bounds.cpp
  src/gameplay/player_vertical_acceleration.cpp
  src/gameplay/player_reverse_transition.cpp
  src/gameplay/player_mode_transition.cpp
  src/gameplay/player_collision_contacts.cpp
  src/gameplay/player_collision_store.cpp
  src/gameplay/player_fall_predicates.cpp
  src/gameplay/player_jump_velocity.cpp
  src/gameplay/player_jump_activation.cpp
  src/gameplay/player_jump_accounting.cpp
  src/gameplay/flying_gravity_flip.cpp
  src/gameplay/player_object_update_jump_variables.cpp
  src/gameplay/player_object_ground_reference.cpp
  src/gameplay/player_object_reset_collision_values.cpp
  # Batch 09: verified PlayerObject state ports
  src/gameplay/player_object_state.cpp
  # Batch 15: exact PlayerObject::updateSpecial circular history sampler (ARM64 0x622B40)
  src/gameplay/player_special_history.cpp
  # Batch 11: preserve signed CCRect geometry
  src/gameplay/game_object_slope.cpp
  src/gameplay/game_object_rect.cpp
  # Batch 14: exact GJBaseGameLayer frame-step branches
  src/gameplay/game_layer_time_warp.cpp
  src/gameplay/player_modifiers.cpp
  src/gameplay/ground_object_state.cpp
  src/gameplay/player_boundary_collision.cpp
  src/gameplay/player_object_collision.cpp
  src/gameplay/game_layer_move_actions.cpp
  # Batch 14: dual-player control sync
  # Batch 14: collision blocks before player simulation
  # Batch 14: secondary-player control copy
  # Batch 14: collision gate and position snapshot
  src/gameplay/game_layer_frame_step.cpp
  src/gameplay/game_layer_substep_planner.cpp
  src/gameplay/state_trigger_queue.cpp
  src/gameplay/game_layer_simulation_runner.cpp
  # PlayLayer lifecycle recovered from GD 2.2081 init/setup/object-finalization routines
  src/gameplay/play_layer_lifecycle.cpp
  # Engine-neutral parsing of serialized GD object records (2.2081)
  src/gameplay/object_record_parser.cpp
  # Exact GameToolbox::hsvFromString tokenization and 16-byte result recovery.
  src/gameplay/hsv_from_string.cpp
  # Typed projection of Geode-verified Geometry Dash 2.2081 object fields
  src/gameplay/game_object_record.cpp
  # Engine-neutral color-ID and HSV assignment plan from objectFromVector.
  src/gameplay/game_object_color_setup.cpp
  src/gameplay/game_object_factory_transform.cpp
  src/gameplay/game_object_factory_plan.cpp
  # Logical PlayLayer::addObject registration, separated from scene presentation.
  src/gameplay/play_layer_object_registration.cpp
  src/gameplay/play_layer_factory_pipeline.cpp
)
target_include_directories(falkana_gameplay PUBLIC include)
# The gameplay core is intended to be linked into the Android shared library.
# Keep its static objects position-independent for ELF .so linkage.
set_target_properties(falkana_gameplay PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_compile_features(falkana_gameplay PUBLIC cxx_std_17)
target_compile_options(falkana_gameplay PRIVATE -Wall -Wextra -Wpedantic)

option(FALKANA_BUILD_TESTS "Build standalone gameplay-core tests" ON)
if(FALKANA_BUILD_TESTS)
  enable_testing()

  add_executable(falkana_worker_pool_tests tests/runtime/worker_pool_tests.cpp)
  target_link_libraries(falkana_worker_pool_tests PRIVATE falkana_gameplay)
  add_test(NAME falkana_worker_pool_tests COMMAND falkana_worker_pool_tests)

  add_executable(falkana_motion_depth_pipeline_tests tests/gameplay/motion_depth_pipeline_tests.cpp)
  target_link_libraries(falkana_motion_depth_pipeline_tests PRIVATE falkana_gameplay)
  add_test(NAME falkana_motion_depth_pipeline_tests COMMAND falkana_motion_depth_pipeline_tests)

  add_executable(falkana_android64_member_access_evidence_tests tests/gameplay/android64_member_access_evidence_tests.cpp)
  target_link_libraries(falkana_android64_member_access_evidence_tests PRIVATE falkana_gameplay)
  add_test(NAME falkana_android64_member_access_evidence_tests COMMAND falkana_android64_member_access_evidence_tests)

  add_executable(falkana_simulation_tick_scheduler_tests tests/gameplay/simulation_tick_scheduler_tests.cpp)
  target_link_libraries(falkana_simulation_tick_scheduler_tests PRIVATE falkana_gameplay)
  add_test(NAME falkana_simulation_tick_scheduler_tests COMMAND falkana_simulation_tick_scheduler_tests)

  add_executable(falkana_gameplay_tests tests/gameplay/physics_tests.cpp)
  target_link_libraries(falkana_gameplay_tests PRIVATE falkana_gameplay)
  add_test(NAME falkana_gameplay_tests COMMAND falkana_gameplay_tests)

  add_executable(falkana_game_object_section_index_tests tests/gameplay/game_object_section_index_tests.cpp)
  target_link_libraries(falkana_game_object_section_index_tests PRIVATE falkana_gameplay)
  add_test(NAME falkana_game_object_section_index_tests COMMAND falkana_game_object_section_index_tests)

  add_executable(falkana_section_collision_integration_tests tests/gameplay/section_collision_integration_tests.cpp)
  target_link_libraries(falkana_section_collision_integration_tests PRIVATE falkana_gameplay)
  add_test(NAME falkana_section_collision_integration_tests COMMAND falkana_section_collision_integration_tests)

  add_executable(falkana_collision_tests tests/gameplay/collision_pipeline_tests.cpp)
  add_executable(falkana_collision_dispatch_tests tests/gameplay/collision_dispatch_tests.cpp)
  target_link_libraries(falkana_collision_dispatch_tests PRIVATE falkana_gameplay)
  add_test(NAME falkana_collision_dispatch_tests COMMAND falkana_collision_dispatch_tests)
  add_executable(falkana_player_pre_collision_tests tests/gameplay/player_pre_collision_tests.cpp)
  add_executable(falkana_player_collision_motion_tests tests/gameplay/player_collision_motion_tests.cpp)
  target_link_libraries(falkana_collision_tests PRIVATE falkana_gameplay)
  target_link_libraries(falkana_player_pre_collision_tests PRIVATE falkana_gameplay)
  target_link_libraries(falkana_player_collision_motion_tests PRIVATE falkana_gameplay)
  add_test(NAME falkana_collision_tests COMMAND falkana_collision_tests)
  add_test(NAME falkana_player_pre_collision_tests COMMAND falkana_player_pre_collision_tests)
  add_test(NAME falkana_player_collision_motion_tests COMMAND falkana_player_collision_motion_tests)

  add_executable(falkana_player_update_tests tests/gameplay/player_update_tests.cpp)
  add_executable(falkana_player_move_delta_tests tests/gameplay/player_move_delta_tests.cpp)
  add_executable(falkana_player_movement_damping_tests tests/gameplay/player_movement_damping_tests.cpp)
  add_executable(falkana_player_velocity_step_tests tests/gameplay/player_velocity_step_tests.cpp)
  add_executable(falkana_player_velocity_bounds_tests tests/gameplay/player_velocity_bounds_tests.cpp)
  add_executable(falkana_player_vertical_acceleration_tests tests/gameplay/player_vertical_acceleration_tests.cpp)
  add_executable(falkana_player_reverse_transition_tests tests/gameplay/player_reverse_transition_tests.cpp)
  add_executable(falkana_player_mode_transition_tests tests/gameplay/player_mode_transition_tests.cpp)
  target_link_libraries(falkana_player_update_tests PRIVATE falkana_gameplay)
  add_test(NAME falkana_player_update_tests COMMAND falkana_player_update_tests)
  target_link_libraries(falkana_player_move_delta_tests PRIVATE falkana_gameplay)
  add_test(NAME falkana_player_move_delta_tests COMMAND falkana_player_move_delta_tests)
  target_link_libraries(falkana_player_movement_damping_tests PRIVATE falkana_gameplay)
  add_test(NAME falkana_player_movement_damping_tests COMMAND falkana_player_movement_damping_tests)
  target_link_libraries(falkana_player_velocity_step_tests PRIVATE falkana_gameplay)
  target_link_libraries(falkana_player_velocity_bounds_tests PRIVATE falkana_gameplay)
  target_link_libraries(falkana_player_vertical_acceleration_tests PRIVATE falkana_gameplay)
  add_test(NAME falkana_player_velocity_step_tests COMMAND falkana_player_velocity_step_tests)
  add_test(NAME falkana_player_velocity_bounds_tests COMMAND falkana_player_velocity_bounds_tests)
  add_test(NAME falkana_player_vertical_acceleration_tests COMMAND falkana_player_vertical_acceleration_tests)
  target_link_libraries(falkana_player_reverse_transition_tests PRIVATE falkana_gameplay)
  target_link_libraries(falkana_player_mode_transition_tests PRIVATE falkana_gameplay)
  add_test(NAME falkana_player_reverse_transition_tests COMMAND falkana_player_reverse_transition_tests)
  add_test(NAME falkana_player_mode_transition_tests COMMAND falkana_player_mode_transition_tests)

  add_executable(falkana_player_collision_contacts_tests tests/gameplay/player_collision_contacts_tests.cpp)
  add_executable(falkana_player_collision_store_tests tests/gameplay/player_collision_store_tests.cpp)
  target_link_libraries(falkana_player_collision_contacts_tests PRIVATE falkana_gameplay)
  target_link_libraries(falkana_player_collision_store_tests PRIVATE falkana_gameplay)
  add_test(NAME falkana_player_collision_contacts_tests COMMAND falkana_player_collision_contacts_tests)
  add_test(NAME falkana_player_collision_store_tests COMMAND falkana_player_collision_store_tests)

  add_executable(falkana_player_fall_predicates_tests tests/gameplay/player_fall_predicates_tests.cpp)
  add_executable(falkana_player_jump_velocity_tests tests/gameplay/player_jump_velocity_tests.cpp)
  add_executable(falkana_player_jump_activation_tests tests/gameplay/player_jump_activation_tests.cpp)
  add_executable(falkana_player_jump_accounting_tests tests/gameplay/player_jump_accounting_tests.cpp)
  add_executable(falkana_flying_gravity_flip_tests tests/gameplay/flying_gravity_flip_tests.cpp)
  add_executable(falkana_player_object_update_jump_variables_tests tests/gameplay/player_object_update_jump_variables_tests.cpp)
  add_executable(falkana_player_object_ground_reference_tests tests/gameplay/player_object_ground_reference_tests.cpp)
  add_executable(falkana_player_object_reset_collision_values_tests tests/gameplay/player_object_reset_collision_values_tests.cpp)
  target_link_libraries(falkana_player_jump_velocity_tests PRIVATE falkana_gameplay)
  add_test(NAME falkana_player_jump_velocity_tests COMMAND falkana_player_jump_velocity_tests)
  target_link_libraries(falkana_player_jump_activation_tests PRIVATE falkana_gameplay)
  add_test(NAME falkana_player_jump_activation_tests COMMAND falkana_player_jump_activation_tests)
  target_link_libraries(falkana_player_jump_accounting_tests PRIVATE falkana_gameplay)
  add_test(NAME falkana_player_jump_accounting_tests COMMAND falkana_player_jump_accounting_tests)
  target_link_libraries(falkana_flying_gravity_flip_tests PRIVATE falkana_gameplay)
  target_link_libraries(falkana_player_object_update_jump_variables_tests PRIVATE falkana_gameplay)
  target_link_libraries(falkana_player_object_ground_reference_tests PRIVATE falkana_gameplay)
  target_link_libraries(falkana_player_object_reset_collision_values_tests PRIVATE falkana_gameplay)
  add_test(NAME falkana_flying_gravity_flip_tests COMMAND falkana_flying_gravity_flip_tests)
  add_test(NAME falkana_player_object_update_jump_variables_tests COMMAND falkana_player_object_update_jump_variables_tests)
  add_test(NAME falkana_player_object_ground_reference_tests COMMAND falkana_player_object_ground_reference_tests)
  add_test(NAME falkana_player_object_reset_collision_values_tests COMMAND falkana_player_object_reset_collision_values_tests)
  target_link_libraries(falkana_player_fall_predicates_tests PRIVATE falkana_gameplay)
  add_test(NAME falkana_player_fall_predicates_tests COMMAND falkana_player_fall_predicates_tests)

  add_executable(falkana_player_modifiers_tests tests/gameplay/player_modifiers_tests.cpp)
  target_link_libraries(falkana_player_modifiers_tests PRIVATE falkana_gameplay)
  add_test(NAME falkana_player_modifiers_tests COMMAND falkana_player_modifiers_tests)

  add_executable(falkana_ground_object_state_tests tests/gameplay/ground_object_state_tests.cpp)
  target_link_libraries(falkana_ground_object_state_tests PRIVATE falkana_gameplay)
  add_test(NAME falkana_ground_object_state_tests COMMAND falkana_ground_object_state_tests)

  add_executable(falkana_player_boundary_collision_tests tests/gameplay/player_boundary_collision_tests.cpp)
  target_link_libraries(falkana_player_boundary_collision_tests PRIVATE falkana_gameplay)
  add_test(NAME falkana_player_boundary_collision_tests COMMAND falkana_player_boundary_collision_tests)

  add_executable(falkana_game_layer_time_warp_tests tests/gameplay/game_layer_time_warp_tests.cpp)
  target_link_libraries(falkana_game_layer_time_warp_tests PRIVATE falkana_gameplay)
  add_test(NAME falkana_game_layer_time_warp_tests COMMAND falkana_game_layer_time_warp_tests)

  add_executable(falkana_game_object_rect_tests tests/gameplay/game_object_rect_tests.cpp)
  target_link_libraries(falkana_game_object_rect_tests PRIVATE falkana_gameplay)
  add_test(NAME falkana_game_object_rect_tests COMMAND falkana_game_object_rect_tests)

  add_executable(falkana_game_object_slope_tests tests/gameplay/game_object_slope_tests.cpp)
  target_link_libraries(falkana_game_object_slope_tests PRIVATE falkana_gameplay)
  add_test(NAME falkana_game_object_slope_tests COMMAND falkana_game_object_slope_tests)

  add_executable(falkana_player_object_state_tests tests/gameplay/player_object_state_tests.cpp)
  target_link_libraries(falkana_player_object_state_tests PRIVATE falkana_gameplay)
  add_test(NAME falkana_player_object_state_tests COMMAND falkana_player_object_state_tests)

  add_executable(falkana_player_special_history_tests tests/gameplay/player_special_history_tests.cpp)
  target_link_libraries(falkana_player_special_history_tests PRIVATE falkana_gameplay)
  add_test(NAME falkana_player_special_history_tests COMMAND falkana_player_special_history_tests)

  add_executable(falkana_player_object_collision_tests tests/gameplay/player_object_collision_tests.cpp)
  target_link_libraries(falkana_player_object_collision_tests PRIVATE falkana_gameplay)
  add_test(NAME falkana_player_object_collision_tests COMMAND falkana_player_object_collision_tests)

  add_executable(falkana_game_layer_move_actions_tests tests/gameplay/game_layer_move_actions_tests.cpp)
  target_link_libraries(falkana_game_layer_move_actions_tests PRIVATE falkana_gameplay)
  add_test(NAME falkana_game_layer_move_actions_tests COMMAND falkana_game_layer_move_actions_tests)

  add_executable(falkana_game_layer_frame_step_tests tests/gameplay/game_layer_frame_step_tests.cpp)
  target_link_libraries(falkana_game_layer_frame_step_tests PRIVATE falkana_gameplay)
  add_test(NAME falkana_game_layer_frame_step_tests COMMAND falkana_game_layer_frame_step_tests)

  add_executable(falkana_game_layer_substep_planner_tests tests/gameplay/game_layer_substep_planner_tests.cpp)
  target_link_libraries(falkana_game_layer_substep_planner_tests PRIVATE falkana_gameplay)
  add_test(NAME falkana_game_layer_substep_planner_tests COMMAND falkana_game_layer_substep_planner_tests)

  add_executable(falkana_state_trigger_queue_tests tests/gameplay/state_trigger_queue_tests.cpp)
  target_link_libraries(falkana_state_trigger_queue_tests PRIVATE falkana_gameplay)
  add_test(NAME falkana_state_trigger_queue_tests COMMAND falkana_state_trigger_queue_tests)

  add_executable(falkana_game_layer_simulation_runner_tests tests/gameplay/game_layer_simulation_runner_tests.cpp)
  target_link_libraries(falkana_game_layer_simulation_runner_tests PRIVATE falkana_gameplay)
  add_test(NAME falkana_game_layer_simulation_runner_tests COMMAND falkana_game_layer_simulation_runner_tests)

  add_executable(falkana_play_layer_lifecycle_tests tests/gameplay/play_layer_lifecycle_tests.cpp)
  target_link_libraries(falkana_play_layer_lifecycle_tests PRIVATE falkana_gameplay)
  add_test(NAME falkana_play_layer_lifecycle_tests COMMAND falkana_play_layer_lifecycle_tests)

  add_executable(falkana_object_record_parser_tests tests/gameplay/object_record_parser_tests.cpp)
  target_link_libraries(falkana_object_record_parser_tests PRIVATE falkana_gameplay)
  add_test(NAME falkana_object_record_parser_tests COMMAND falkana_object_record_parser_tests)

  add_executable(falkana_hsv_from_string_tests tests/gameplay/hsv_from_string_tests.cpp)
  target_link_libraries(falkana_hsv_from_string_tests PRIVATE falkana_gameplay)
  add_test(NAME falkana_hsv_from_string_tests COMMAND falkana_hsv_from_string_tests)

  add_executable(falkana_game_object_record_tests tests/gameplay/game_object_record_tests.cpp)
  target_link_libraries(falkana_game_object_record_tests PRIVATE falkana_gameplay)
  add_test(NAME falkana_game_object_record_tests COMMAND falkana_game_object_record_tests)

  add_executable(falkana_game_object_color_setup_tests tests/gameplay/game_object_color_setup_tests.cpp)
  target_link_libraries(falkana_game_object_color_setup_tests PRIVATE falkana_gameplay)
  add_test(NAME falkana_game_object_color_setup_tests COMMAND falkana_game_object_color_setup_tests)

  add_executable(falkana_game_object_factory_transform_tests tests/gameplay/game_object_factory_transform_tests.cpp)
  add_executable(falkana_game_object_factory_plan_tests tests/gameplay/game_object_factory_plan_tests.cpp)
  target_link_libraries(falkana_game_object_factory_transform_tests PRIVATE falkana_gameplay)
  target_link_libraries(falkana_game_object_factory_plan_tests PRIVATE falkana_gameplay)
  add_test(NAME falkana_game_object_factory_transform_tests COMMAND falkana_game_object_factory_transform_tests)
  add_test(NAME falkana_game_object_factory_plan_tests COMMAND falkana_game_object_factory_plan_tests)

  add_executable(falkana_play_layer_object_registration_tests tests/gameplay/play_layer_object_registration_tests.cpp)
  target_link_libraries(falkana_play_layer_object_registration_tests PRIVATE falkana_gameplay)
  add_test(NAME falkana_play_layer_object_registration_tests COMMAND falkana_play_layer_object_registration_tests)

  add_executable(falkana_play_layer_factory_pipeline_tests tests/gameplay/play_layer_factory_pipeline_tests.cpp)
  target_link_libraries(falkana_play_layer_factory_pipeline_tests PRIVATE falkana_gameplay)
  add_test(NAME falkana_play_layer_factory_pipeline_tests COMMAND falkana_play_layer_factory_pipeline_tests)

  # Release builds define NDEBUG; keep assert-based regression checks active.
  foreach(test_target IN ITEMS
      falkana_worker_pool_tests
      falkana_motion_depth_pipeline_tests
      falkana_simulation_tick_scheduler_tests
      falkana_gameplay_tests
      falkana_collision_tests
      falkana_game_object_section_index_tests
      falkana_collision_dispatch_tests
      falkana_player_pre_collision_tests
      falkana_player_collision_motion_tests
      falkana_player_update_tests
      falkana_player_move_delta_tests
      falkana_player_movement_damping_tests
      falkana_player_velocity_step_tests
      falkana_player_velocity_bounds_tests
      falkana_player_vertical_acceleration_tests
      falkana_player_reverse_transition_tests
      falkana_player_mode_transition_tests
      falkana_player_collision_contacts_tests
      falkana_player_collision_store_tests
      falkana_player_fall_predicates_tests
      falkana_player_jump_velocity_tests
      falkana_player_jump_activation_tests
      falkana_player_jump_accounting_tests
      falkana_flying_gravity_flip_tests
      falkana_player_object_update_jump_variables_tests
      falkana_player_object_ground_reference_tests
      falkana_player_object_reset_collision_values_tests
      falkana_player_modifiers_tests
      falkana_ground_object_state_tests
      falkana_player_boundary_collision_tests
      falkana_player_object_collision_tests
      falkana_player_object_state_tests
      falkana_player_special_history_tests
      falkana_game_object_slope_tests
      falkana_game_object_rect_tests
      falkana_game_layer_time_warp_tests
      falkana_game_layer_move_actions_tests
      falkana_game_layer_frame_step_tests
      falkana_game_layer_substep_planner_tests
      falkana_state_trigger_queue_tests
      falkana_game_layer_simulation_runner_tests
      falkana_play_layer_lifecycle_tests
      falkana_object_record_parser_tests
      falkana_hsv_from_string_tests
      falkana_game_object_record_tests
      falkana_game_object_color_setup_tests
      falkana_game_object_factory_transform_tests
      falkana_game_object_factory_plan_tests
      falkana_play_layer_object_registration_tests
      falkana_play_layer_factory_pipeline_tests)
    target_compile_options(${test_target} PRIVATE -UNDEBUG)
  endforeach()
endif()
