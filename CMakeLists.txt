cmake_minimum_required(VERSION 3.21)
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/VERSION" EARTHWORKS_VERSION_STRING LIMIT_COUNT 1)
if(NOT EARTHWORKS_VERSION_STRING MATCHES "^([0-9]+\\.[0-9]+\\.[0-9]+)([-+][A-Za-z0-9.-]+)?$")
    message(FATAL_ERROR "VERSION must contain a semantic version and optional suffix.")
endif()
set(EARTHWORKS_CMAKE_VERSION "${CMAKE_MATCH_1}")
project(EarthworksPlanning VERSION "${EARTHWORKS_CMAKE_VERSION}" LANGUAGES CXX)
# Retain the isolated developer review build and restore normal maintainer builds.
# Neither CMake path installs or publishes anything.
option(EARTHWORKS_COMPILE_REVIEW_ONLY "Build in the isolated review directory" OFF)
if(EARTHWORKS_COMPILE_REVIEW_ONLY AND NOT CMAKE_BINARY_DIR STREQUAL "${CMAKE_CURRENT_SOURCE_DIR}/build/compile-review")
    message(FATAL_ERROR "Use build/compile-review for an isolated review build.")
endif()
option(EARTHWORKS_TRACE_FAULT "Enable temporary native fault tracing during investigation" OFF)
option(EARTHWORKS_DEVELOPER_UI "Include the technical workforce inspector" OFF)

if(NOT WIN32 OR NOT MSVC OR NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
    message(FATAL_ERROR "Use the Microsoft x64 C++ toolchain on Windows.")
endif()

set(TESMIO_SDK_DIR "${CMAKE_CURRENT_SOURCE_DIR}/external/TesmioLoader" CACHE PATH "Pinned TesmioLoader checkout")
if(NOT EXISTS "${TESMIO_SDK_DIR}/src/tesmio_api.h")
    message(FATAL_ERROR "SDK missing. Run scripts/Fetch-Dependencies.ps1 first.")
endif()

file(SHA256 "${TESMIO_SDK_DIR}/src/tesmio_api.h" sdk_header_hash)
if(NOT sdk_header_hash STREQUAL "5daaf51ec1f6a5f279868bb039f01719931dfba0be69312a75863073ceac04a6")
    message(FATAL_ERROR "SDK header differs from the pinned API 4 header. Review dependencies.lock.json.")
endif()

set(IMGUI_DIR "${CMAKE_CURRENT_SOURCE_DIR}/external/ImGui")
if(NOT EXISTS "${IMGUI_DIR}/imgui.cpp")
    message(FATAL_ERROR "Pinned upstream ImGui checkout missing. Run scripts/Fetch-Dependencies.ps1.")
endif()
add_library(earthworks_imgui STATIC
    "${IMGUI_DIR}/imgui.cpp" "${IMGUI_DIR}/imgui_draw.cpp"
    "${IMGUI_DIR}/imgui_tables.cpp" "${IMGUI_DIR}/imgui_widgets.cpp"
    "${IMGUI_DIR}/backends/imgui_impl_win32.cpp" "${IMGUI_DIR}/backends/imgui_impl_dx11.cpp")
target_include_directories(earthworks_imgui SYSTEM PUBLIC "${IMGUI_DIR}" "${IMGUI_DIR}/backends")
target_compile_definitions(earthworks_imgui PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
set_property(TARGET earthworks_imgui PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/generated")
configure_file(src/plugin/version.h.in "${CMAKE_CURRENT_BINARY_DIR}/generated/earthworks_version.h" @ONLY)
add_library(EarthworksPlanning SHARED src/plugin/plugin.cpp src/plugin/target_version.cpp src/core/planning.cpp src/core/blueprints.cpp src/core/productivity.cpp src/core/state_store.cpp src/core/user_settings.cpp src/core/localization.cpp src/runtime/runtime.cpp src/runtime/save_store.cpp src/runtime/native_terrain_edit_hook.cpp src/runtime/native_building_language.cpp src/runtime/workforce_probe.cpp src/runtime/vehicle_filter.cpp src/ui/overlay.cpp src/ui/game_underlay.cpp)
target_sources(EarthworksPlanning PRIVATE src/runtime/terrain_menu.cpp)
target_link_libraries(EarthworksPlanning PRIVATE earthworks_imgui d3d11 dxgi d3dcompiler dwmapi bcrypt windowscodecs ole32 shell32)
target_include_directories(EarthworksPlanning SYSTEM PRIVATE "${TESMIO_SDK_DIR}/src")
target_include_directories(EarthworksPlanning PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/generated")
target_compile_features(EarthworksPlanning PRIVATE cxx_std_17)
target_compile_definitions(EarthworksPlanning PRIVATE
    WIN32_LEAN_AND_MEAN NOMINMAX
)
if(EARTHWORKS_DEVELOPER_UI)
    target_compile_definitions(EarthworksPlanning PRIVATE EARTHWORKS_DEVELOPER_UI=1)
endif()
if(EARTHWORKS_TRACE_FAULT)
    target_compile_definitions(EarthworksPlanning PRIVATE EARTHWORKS_TRACE_FAULT)
endif()
target_compile_options(EarthworksPlanning PRIVATE /W4 /WX /permissive- /utf-8)
target_link_options(EarthworksPlanning PRIVATE "/MAP:${CMAKE_BINARY_DIR}/bin/EarthworksPlanning.map")
set_property(TARGET EarthworksPlanning PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
set_target_properties(EarthworksPlanning PROPERTIES
    PREFIX ""
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
    ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib"
    PDB_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)

enable_testing()
add_executable(planning_checks tests/planning_checks.cpp src/core/planning.cpp)
target_compile_features(planning_checks PRIVATE cxx_std_17)
target_include_directories(planning_checks PRIVATE src/core)
target_compile_options(planning_checks PRIVATE /W4 /WX /utf-8)
set_property(TARGET planning_checks PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
add_test(NAME geometry_and_draft_history COMMAND planning_checks)
add_executable(terrain_save_checks tests/terrain_save_checks.cpp)
target_compile_features(terrain_save_checks PRIVATE cxx_std_17)
target_compile_options(terrain_save_checks PRIVATE /W4 /WX /utf-8)
set_property(TARGET terrain_save_checks PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
add_executable(workforce_checks tests/workforce_checks.cpp tests/workforce_debug_switch.cpp src/runtime/workforce_probe.cpp src/runtime/vehicle_filter.cpp src/core/productivity.cpp)
target_include_directories(workforce_checks SYSTEM PRIVATE "${TESMIO_SDK_DIR}/src")
target_compile_features(workforce_checks PRIVATE cxx_std_17)
target_compile_options(workforce_checks PRIVATE /W4 /WX /utf-8)
target_compile_definitions(workforce_checks PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
set_property(TARGET workforce_checks PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
add_test(NAME synthetic_workforce_readings COMMAND workforce_checks)

# Private slope preview: keep assertions active in Release.
foreach(slope_test IN ITEMS slope_edge_slope_test slope_display_test slope_plan_test precision_slope_test site_edit_history_test uniform_ramp_test native_probe_test)
    add_executable(${slope_test} tests/${slope_test}.cpp)
    target_compile_features(${slope_test} PRIVATE cxx_std_17)
    target_compile_options(${slope_test} PRIVATE /W4 /WX /utf-8 /UNDEBUG)
    add_test(NAME ${slope_test} COMMAND ${slope_test})
endforeach()

target_sources(site_edit_history_test PRIVATE src/core/planning.cpp)

target_sources(uniform_ramp_test PRIVATE src/core/planning.cpp)

# C2c2b: compile and execute bounded survey tests on Windows too.
foreach(audit_test IN ITEMS native_boundary_audit_test full_site_audit_test optional_boundary_session_test)
    add_executable(${audit_test} tests/${audit_test}.cpp src/core/planning.cpp)
    target_compile_features(${audit_test} PRIVATE cxx_std_17)
    target_compile_options(${audit_test} PRIVATE /W4 /WX /utf-8 /UNDEBUG)
    target_include_directories(${audit_test} PRIVATE src/core)
    add_test(NAME ${audit_test} COMMAND ${audit_test})
endforeach()

add_executable(slim_work_check_test tests/slim_work_check_test.cpp src/core/planning.cpp)
target_compile_features(slim_work_check_test PRIVATE cxx_std_17)
target_compile_options(slim_work_check_test PRIVATE /W4 /WX /utf-8 /UNDEBUG)
add_test(NAME slim_work_check COMMAND slim_work_check_test)

add_executable(scheduler_debug_policy_test tests/scheduler_debug_policy_test.cpp)
target_compile_features(scheduler_debug_policy_test PRIVATE cxx_std_17)
target_compile_options(scheduler_debug_policy_test PRIVATE /W4 /WX /utf-8 /UNDEBUG)
add_test(NAME scheduler_debug_policy COMMAND scheduler_debug_policy_test)

add_executable(slim_site_state_test tests/slim_site_state_test.cpp src/core/planning.cpp src/core/state_store.cpp)
target_compile_features(slim_site_state_test PRIVATE cxx_std_17)
target_compile_options(slim_site_state_test PRIVATE /W4 /WX /utf-8 /UNDEBUG)
add_test(NAME slim_site_state COMMAND slim_site_state_test)

# D1 portable custom profile and save/history tests.
add_executable(custom_side_slopes_test tests/custom_side_slopes_test.cpp src/core/planning.cpp)
add_executable(custom_slope_state_test tests/custom_slope_state_test.cpp src/core/planning.cpp src/core/state_store.cpp)
foreach(d1_test IN ITEMS custom_side_slopes_test custom_slope_state_test)
    target_compile_features(${d1_test} PRIVATE cxx_std_17)
    target_compile_options(${d1_test} PRIVATE /W4 /WX /utf-8 /UNDEBUG)
    add_test(NAME ${d1_test} COMMAND ${d1_test})
endforeach()

# D2-D4 UI-only targeted tests; the Windows INI test uses a unique temporary LOCALAPPDATA.
add_executable(ui_layout_test tests/ui_layout_test.cpp)
add_executable(mode_button_layout_test tests/mode_button_layout_test.cpp)
add_executable(ui_layout_ini_windows_test tests/ui_layout_ini_windows_test.cpp src/core/user_settings.cpp src/core/localization.cpp)
foreach(ui_test IN ITEMS ui_layout_test ui_layout_ini_windows_test mode_button_layout_test)
    target_compile_features(${ui_test} PRIVATE cxx_std_17)
    target_compile_options(${ui_test} PRIVATE /W4 /WX /utf-8 /UNDEBUG)
    target_compile_definitions(${ui_test} PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
    add_test(NAME ${ui_test} COMMAND ${ui_test})
endforeach()

# Fix1: UI-only ramp profile model tests, including custom/standard cases.
add_executable(ramp_preview_test tests/ramp_preview_test.cpp src/core/planning.cpp)
target_compile_features(ramp_preview_test PRIVATE cxx_std_17)
target_compile_options(ramp_preview_test PRIVATE /W4 /WX /utf-8 /UNDEBUG)
add_test(NAME ramp_preview_test COMMAND ramp_preview_test)

# R5.1: portable X/Z geometry and compatibility with existing planning history.
add_executable(precision_dimensions_test tests/precision_dimensions_test.cpp src/core/planning.cpp)
target_compile_features(precision_dimensions_test PRIVATE cxx_std_17)
target_compile_options(precision_dimensions_test PRIVATE /W4 /WX /utf-8 /UNDEBUG)
add_test(NAME precision_dimensions_test COMMAND precision_dimensions_test)

# R5 Fix1: common-scale diagrams and signed display tilt, no runtime changes.
add_executable(diagram_geometry_test tests/diagram_geometry_test.cpp src/core/planning.cpp)
target_compile_features(diagram_geometry_test PRIVATE cxx_std_17)
target_compile_options(diagram_geometry_test PRIVATE /W4 /WX /utf-8 /UNDEBUG)
add_test(NAME diagram_geometry_test COMMAND diagram_geometry_test)

# R6 foundation: value-only Blueprint capture, placement and file exchange.
# Not connected to runtime commands or UI yet.
add_executable(blueprints_test tests/blueprints_test.cpp src/core/blueprints.cpp src/core/planning.cpp src/core/state_store.cpp src/core/localization.cpp)
target_compile_features(blueprints_test PRIVATE cxx_std_17)
target_compile_options(blueprints_test PRIVATE /W4 /WX /utf-8 /UNDEBUG)
target_compile_definitions(blueprints_test PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
add_test(NAME blueprints_test COMMAND blueprints_test)

# R6 Fix1: actual saved Blueprint, request-only file/cache and target-project tests.
add_executable(blueprint_library_test tests/blueprint_library_test.cpp src/core/blueprints.cpp src/core/planning.cpp src/core/state_store.cpp src/core/localization.cpp)
target_compile_features(blueprint_library_test PRIVATE cxx_std_17)
target_compile_options(blueprint_library_test PRIVATE /W4 /WX /utf-8 /UNDEBUG)
target_compile_definitions(blueprint_library_test PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
add_test(NAME blueprint_library_test COMMAND blueprint_library_test "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/Site-5-test.ewblueprint")
add_executable(blueprint_migration_test tests/blueprint_migration_test.cpp src/core/blueprints.cpp src/core/planning.cpp src/core/state_store.cpp src/core/localization.cpp)
target_compile_features(blueprint_migration_test PRIVATE cxx_std_17)
target_compile_options(blueprint_migration_test PRIVATE /W4 /WX /utf-8 /UNDEBUG)
target_compile_definitions(blueprint_migration_test PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
add_test(NAME blueprint_migration_test COMMAND blueprint_migration_test "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/Site-5-test.ewblueprint")

# R7: section core and portable chart geometry.
foreach(section_test IN ITEMS terrain_section_test terrain_section_diagram_test)
    add_executable(${section_test} tests/${section_test}.cpp src/core/planning.cpp)
    target_compile_features(${section_test} PRIVATE cxx_std_17)
    target_compile_options(${section_test} PRIVATE /W4 /WX /utf-8 /UNDEBUG)
    add_test(NAME ${section_test} COMMAND ${section_test})
endforeach()

add_executable(terrain_tools_button_test tests/terrain_tools_button_test.cpp)
target_include_directories(terrain_tools_button_test PRIVATE src/plugin)
target_compile_features(terrain_tools_button_test PRIVATE cxx_std_17)
target_compile_options(terrain_tools_button_test PRIVATE /W4 /WX /utf-8 /UNDEBUG)
add_test(NAME terrain_tools_button_test COMMAND terrain_tools_button_test)

add_executable(terrain_menu_test tests/terrain_menu_test.cpp src/runtime/terrain_menu.cpp)
target_include_directories(terrain_menu_test PRIVATE src/plugin src/runtime)
target_include_directories(terrain_menu_test SYSTEM PRIVATE "${TESMIO_SDK_DIR}/src")
target_compile_features(terrain_menu_test PRIVATE cxx_std_17)
target_compile_definitions(terrain_menu_test PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(terrain_menu_test PRIVATE /W4 /WX /utf-8 /UNDEBUG)
add_test(NAME terrain_menu_test COMMAND terrain_menu_test)

add_executable(import_chain_test tests/import_chain_test.cpp)
target_include_directories(import_chain_test PRIVATE src/ui)
target_compile_features(import_chain_test PRIVATE cxx_std_17)
target_compile_options(import_chain_test PRIVATE /W4 /WX /utf-8 /UNDEBUG)
add_test(NAME import_chain_test COMMAND import_chain_test)

# R8.3A: portable catalog and language-state test.
add_executable(localization_test tests/localization_test.cpp src/core/localization.cpp)
target_compile_features(localization_test PRIVATE cxx_std_17)
target_compile_options(localization_test PRIVATE /W4 /WX /utf-8 /UNDEBUG)
add_test(NAME localization_catalog COMMAND localization_test)

# R8.3E3B: exercise the exact binding source against a test-only API subset.
# The production target still uses the pinned real Tesmio API header.
add_executable(native_building_language_binding_test tests/native_building_language_binding_test.cpp src/runtime/native_building_language.cpp)
target_include_directories(native_building_language_binding_test PRIVATE tests/native_language_mock)
target_compile_features(native_building_language_binding_test PRIVATE cxx_std_17)
target_compile_options(native_building_language_binding_test PRIVATE /W4 /WX /utf-8 /UNDEBUG)
add_test(NAME native_building_language_binding COMMAND native_building_language_binding_test)
add_test(NAME native_building_language_first_patch_failure COMMAND native_building_language_binding_test first)
add_test(NAME native_building_language_second_patch_failure COMMAND native_building_language_binding_test second)
