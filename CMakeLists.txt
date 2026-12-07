# Requires 3.25 because of execute_process, SYSTEM keyword, REQUIRED keyword
cmake_minimum_required(VERSION 3.25)

# Silence unused variable warning when specified from toolchain
if(CMAKE_C_COMPILER)
endif()

set(LIBNAME "octopath_gond")
set(GODOT_PROJECT_DIR "project" CACHE STRING "The directory of a Godot project folder")

# Make sure all the dependencies are satisfied
find_package(Python3 3.4 REQUIRED)
find_program(GIT git REQUIRED)

# Ensure godot-cpp submodule has been updated
if(NOT EXISTS "${CMAKE_CURRENT_LIST_DIR}/godot-cpp/src")
    message(NOTICE "godot-cpp bindings source not found")
    message(NOTICE "initializing/updating the godot-cpp submodule...")

    # update the c++ bindings submodule to populate it with the necessary source for the library
    execute_process(
        COMMAND git submodule update --init godot-cpp
        WORKING_DIRECTORY ${CMAKE_CURRENT_LIST_DIR}
        COMMAND_ERROR_IS_FATAL ANY
    )
endif()

# Match the default and minimum API version in SConstruct.
set(GODOTCPP_DEFAULT_API_VERSION "4.7")
add_subdirectory(godot-cpp SYSTEM)

set(octopath_api_version "${GODOTCPP_DEFAULT_API_VERSION}")
if(GODOTCPP_API_VERSION)
    set(octopath_api_version "${GODOTCPP_API_VERSION}")
endif()
set(octopath_custom_api "${GODOTCPP_CUSTOM_API_FILE}")
if(NOT octopath_custom_api AND GODOTCPP_GDEXTENSION_DIR AND
        NOT GODOTCPP_GDEXTENSION_DIR STREQUAL "gdextension")
    string(REPLACE "." "-" api_version_dashed "${octopath_api_version}")
    set(octopath_custom_api "${GODOTCPP_GDEXTENSION_DIR}/extension_api-${api_version_dashed}.json")
endif()
if(octopath_custom_api)
    get_filename_component(octopath_custom_api "${octopath_custom_api}" ABSOLUTE
        BASE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/godot-cpp")
    file(READ "${octopath_custom_api}" api_json)
    string(JSON api_major GET "${api_json}" header version_major)
    string(JSON api_minor GET "${api_json}" header version_minor)
    set(octopath_api_version "${api_major}.${api_minor}")
endif()
if(octopath_api_version VERSION_LESS GODOTCPP_DEFAULT_API_VERSION)
    message(FATAL_ERROR "Octopath Gond requires Godot API 4.7 or later.")
endif()

# When compiling for emscripten, this toolchainhack needs to be included.
# set(CMAKE_PROJECT_<project-name>_INCLUDE ${godot-cpp_SOURCE_DIR}/cmake/emsdkHack.cmake)

# Make the generated include path available during configuration. Build the
# generate_bindings target to populate it before indexing a fresh build tree.
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/godot-cpp/gen/include")

# Add godot-cpp's module path and include the exported functions.
# This is made available for documentation generation
set(CMAKE_MODULE_PATH "${CMAKE_MODULE_PATH};${godot-cpp_SOURCE_DIR}/cmake")
include(GodotCPPModule)

# The godot-cpp target has some of useful properties attached that can be retrieved like so.
get_target_property(GODOTCPP_SUFFIX godot::cpp GODOTCPP_SUFFIX)
get_target_property(GODOTCPP_PLATFORM godot::cpp GODOTCPP_PLATFORM)

# Now we can specify our own project which will inherit any global cmake properties or variables that have been defined.
project(octopath-gond
    VERSION 1.0
    DESCRIPTION "Octopath Gond building generator for Godot 4.7 or later."
    HOMEPAGE_URL "https://github.com/enetheru/godot-cpp-template/tree/main"
    LANGUAGES CXX
)

# Use the same macOS filename for native and universal libraries, as in SCons.
if(CMAKE_SYSTEM_NAME STREQUAL "Darwin")
    string(CONCAT GODOTCPP_SUFFIX
        ".macos.${GODOTCPP_TARGET}"
        "$<$<STREQUAL:${GODOTCPP_PRECISION},double>:.double>"
        "$<$<NOT:$<BOOL:${GODOTCPP_THREADS}>>:.nothreads>"
    )
endif()

set(LIB_PREFIX "lib")
if(WIN32 OR MSYS)
    set(LIB_PREFIX "")
endif()

add_library(${LIBNAME} SHARED
        src/geometry/uv_projection.h
        src/generators/building/building_constraints.h)

target_sources(${LIBNAME}
    PRIVATE
    src/register_types.cpp
    src/register_types.h
    src/diagnostics/diagnostic.cpp
    src/diagnostics/diagnostic.h
    src/diagnostics/diagnostic_format.cpp
    src/diagnostics/diagnostic_format.h
    src/geometry/uv_projection.cpp
    src/generators/building/building_constraints.cpp
    src/generators/building/envelope/opening_types.cpp
    src/example/example_class.cpp
    src/example/example_class.h
    src/geometry/block_spec.h
    src/geometry/cylinder_builder.cpp
    src/geometry/cylinder_builder.h
    src/geometry/mesh_builder.cpp
    src/geometry/mesh_builder.h
    src/geometry/pivots.h
    src/geometry/rounded_edge_builder.cpp
    src/geometry/rounded_edge_builder.h
    src/geometry/predicates.h
    src/generators/building/building_assembly.cpp
    src/generators/building/building_assembly.h
    src/generators/building/building_generator.cpp
    src/generators/building/building_generator.h
    src/generators/building/model/building_style_snapshot.h
    src/generators/building/model/corner_post_types.h
    src/generators/building/model/facade_layout.h
    src/generators/building/model/opening_style_snapshot.h
    src/generators/building/model/opening_type.h
    src/generators/building/model/resolved_building_config.h
    src/generators/building/profile_resolver.cpp
    src/generators/building/profile_resolver.h
    src/generators/building/resources/building_profile.cpp
    src/generators/building/resources/building_profile.h
    src/generators/building/resources/building_style.cpp
    src/generators/building/resources/building_style.h
    src/generators/building/resources/foundation_style.cpp
    src/generators/building/resources/foundation_style.h
    src/generators/building/resources/floor_style.cpp
    src/generators/building/resources/floor_style.h
    src/generators/building/resources/facade_style.cpp
    src/generators/building/resources/facade_style.h
    src/generators/building/resources/roof_style.cpp
    src/generators/building/resources/roof_style.h
    src/generators/building/resources/building_palette.cpp
    src/generators/building/resources/building_palette.h
    src/generators/building/resources/opening_style.cpp
    src/generators/building/resources/opening_style.h
    src/generators/building/resources/door_style.cpp
    src/generators/building/resources/door_style.h
    src/generators/building/resources/window_style.cpp
    src/generators/building/resources/window_style.h
    src/generators/building/envelope/corner_post_resolver.cpp
    src/generators/building/envelope/corner_post_resolver.h
    src/generators/building/envelope/corner_post_builder.cpp
    src/generators/building/envelope/corner_post_builder.h
    src/generators/building/envelope/wall_planner.cpp
    src/generators/building/envelope/wall_planner.h
    src/generators/building/envelope/wall_builder.cpp
    src/generators/building/envelope/wall_builder.h
    src/generators/building/envelope/facade_assembly.cpp
    src/generators/building/envelope/facade_assembly.h
    src/generators/building/envelope/facade_builder.cpp
    src/generators/building/envelope/facade_builder.h
    src/generators/building/envelope/facade_resolver.cpp
    src/generators/building/envelope/facade_resolver.h
    src/generators/building/envelope/facade_timber_builder.cpp
    src/generators/building/envelope/facade_timber_builder.h
    src/generators/building/envelope/opening_builder.cpp
    src/generators/building/envelope/opening_builder.h
    src/generators/building/envelope/opening_planner.cpp
    src/generators/building/envelope/opening_planner.h
    src/generators/building/envelope/opening_recovery.cpp
    src/generators/building/envelope/opening_recovery.h
    src/generators/building/envelope/opening_resolver.cpp
    src/generators/building/envelope/opening_resolver.h
    src/generators/building/envelope/opening_types.h
    src/generators/building/envelope/shutter_builder.cpp
    src/generators/building/envelope/shutter_builder.h
    src/generators/building/envelope/floor_builder.cpp
    src/generators/building/envelope/floor_builder.h
    src/generators/building/envelope/roof_resolver.cpp
    src/generators/building/envelope/roof_resolver.h
    src/generators/building/envelope/roof_builder.cpp
    src/generators/building/envelope/roof_builder.h
    src/materials/atlas_cache.cpp
    src/materials/atlas_cache.h
    src/materials/surface_finish_snapshot.h
    src/materials/building_materials.h
    src/materials/surface_role.h
    src/materials/material_provider.cpp
    src/materials/material_provider.h
    src/materials/resources/surface_finish.cpp
    src/materials/resources/surface_finish.h
    src/materials/resources/texture_atlas.cpp
    src/materials/resources/texture_atlas.h
    src/scene/scene_assembly.cpp
    src/scene/scene_assembly.h
    src/validation/building_validator.cpp
    src/validation/building_validator.h
    src/validation/field_validator.cpp
    src/validation/field_validator.h
    src/validation/numeric_validator.h
    src/validation/opening_validator.cpp
    src/validation/opening_validator.h
)
target_include_directories(${LIBNAME} PRIVATE src)

# Fetch a list of the xml files to use for documentation and add to our target
file(GLOB_RECURSE DOC_XML LIST_DIRECTORIES NO CONFIGURE_DEPENDS "${PROJECT_SOURCE_DIR}/doc_classes/*.xml")

# conditionally add doc data to compile output
if(DOC_XML)
    if(GODOTCPP_TARGET MATCHES "editor|template_debug")
        target_doc_sources(${LIBNAME} "${DOC_XML}")
    endif()
endif()

target_link_libraries(${LIBNAME} PRIVATE godot-cpp)

set_target_properties(${LIBNAME} PROPERTIES CXX_STANDARD 23 CXX_STANDARD_REQUIRED ON)

set_target_properties(${LIBNAME}
    PROPERTIES
    # The generator expression here prevents msvc from adding a Debug or Release subdir.
    RUNTIME_OUTPUT_DIRECTORY "$<1:${PROJECT_SOURCE_DIR}/bin/${GODOTCPP_PLATFORM}>"

    PREFIX "${LIB_PREFIX}"
    OUTPUT_NAME "${LIBNAME}${GODOTCPP_SUFFIX}"
)

set(GODOT_PROJECT_BINARY_DIR "${PROJECT_SOURCE_DIR}/${GODOT_PROJECT_DIR}/bin/${GODOTCPP_PLATFORM}")

add_custom_command(TARGET ${LIBNAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy "$<TARGET_FILE:${LIBNAME}>" "${GODOT_PROJECT_BINARY_DIR}/$<TARGET_FILE_NAME:${LIBNAME}>"
)
