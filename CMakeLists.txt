cmake_minimum_required(VERSION 3.16.3)

project(matchable VERSION 15.1.0)

option(LIB_ONLY "Build library only (no tests/examples)" OFF)
option(OMIT_BY_INDEX "Omit by index" OFF)
option(DESTROY_STATICS "Destroy statics with the code that built them" OFF)
option(SANITIZE "Build with AddressSanitizer and UndefinedBehaviorSanitizer" OFF)

if(OMIT_BY_INDEX)
    add_definitions(-DMATCHABLE_OMIT_BY_INDEX)
endif()

if(DESTROY_STATICS)
    add_definitions(-DMATCHABLE_DESTROY_STATICS)
endif()

if(SANITIZE)
    if(CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
        message(FATAL_ERROR "SANITIZE needs gcc or clang")
    endif()
    add_compile_options(-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer)
    add_link_options(-fsanitize=address,undefined)
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED True)
if(CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} /Zc:preprocessor")
else()
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Werror -Wextra")
    if (CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
        set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wno-dangling-reference")
    endif()
endif()

include_directories(include)
install(DIRECTORY include/matchable DESTINATION include)



####### Testing ############################################################################################
if(NOT LIB_ONLY)
    # test system
    install(PROGRAMS test_scripts/run_all.sh DESTINATION share/matchable/test/bin/)
    install(PROGRAMS test_scripts/run_test.sh DESTINATION share/matchable/test/bin/)
    install(PROGRAMS test_scripts/list.sh DESTINATION share/matchable/test/bin/)

    # tests
    function(add_matchable_test test_name)
        add_executable(${test_name} test/programs/${test_name}.cpp)
        target_include_directories(${test_name} PRIVATE include)
        target_include_directories(${test_name} PRIVATE test/include)
        target_link_libraries(${test_name} PRIVATE ${ARGN})
        install(TARGETS ${test_name} RUNTIME DESTINATION share/matchable/test/programs)
    endfunction()

    # sources are in link order, which decides static initialization order, so keep them unsorted
    function(add_matchable_multi_tu_test test_name)
        set(srcs "")
        foreach(src ${ARGN})
            list(APPEND srcs test/programs/multi_tu/${src})
        endforeach()
        add_executable(${test_name} ${srcs})
        target_include_directories(${test_name} PRIVATE include)
        target_include_directories(${test_name} PRIVATE test/include)
        install(TARGETS ${test_name} RUNTIME DESTINATION share/matchable/test/programs)
    endfunction()
    add_matchable_multi_tu_test(multi_tu_main_first main.cpp a.cpp b.cpp plain.cpp)
    add_matchable_multi_tu_test(multi_tu_main_middle a.cpp plain.cpp main.cpp b.cpp)
    add_matchable_multi_tu_test(multi_tu_main_last plain.cpp a.cpp b.cpp main.cpp)

    # a unit whose matchables are its own, built with MATCHABLE_DESTROY_STATICS and loaded by a program that
    # counts allocations; the program exports its symbols so a unit with a C++ library of its own linked in
    # calls the program's operator new, and gcc needs -fno-gnu-unique for dlclose to unload the unit
    if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
        add_executable(destroy_statics test/programs/destroy_statics/main.cpp)
        target_include_directories(destroy_statics PRIVATE test/include)
        set_target_properties(destroy_statics PROPERTIES ENABLE_EXPORTS ON)
        target_link_libraries(destroy_statics PRIVATE ${CMAKE_DL_LIBS})
        install(TARGETS destroy_statics RUNTIME DESTINATION share/matchable/test/programs)
        add_library(destroy_statics_unit MODULE test/programs/destroy_statics/unit.cpp)
        target_include_directories(destroy_statics_unit PRIVATE include)
        target_compile_definitions(destroy_statics_unit PRIVATE MATCHABLE_DESTROY_STATICS)
        if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
            target_compile_options(destroy_statics_unit PRIVATE -fno-gnu-unique)
        endif()
        add_dependencies(destroy_statics destroy_statics_unit)
        install(TARGETS destroy_statics_unit LIBRARY DESTINATION share/matchable/test/modules)
    endif()

    # units loaded and unloaded at run time, built with MATCHABLE_UNLOADABLE; the program exports its
    # symbols so the units share its registry, and gcc needs -fno-gnu-unique for dlclose to unload a unit.
    # A unit's storage is the program's, so it is never built with MATCHABLE_DESTROY_STATICS
    if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND NOT DESTROY_STATICS)
        add_executable(grow_unload test/programs/grow_unload/main.cpp)
        target_include_directories(grow_unload PRIVATE include test/include)
        # optimized, the program inlines property storage instead of exporting it, so a unit runs its own
        # copy and is the first to build storage the program goes on using
        target_compile_options(grow_unload PRIVATE -O2)
        set_target_properties(grow_unload PROPERTIES ENABLE_EXPORTS ON)
        target_link_libraries(grow_unload PRIVATE ${CMAKE_DL_LIBS})
        install(TARGETS grow_unload RUNTIME DESTINATION share/matchable/test/programs)
        foreach(version 1 2)
            add_library(grow_unload_unit_${version} MODULE test/programs/grow_unload/unit.cpp)
            target_include_directories(grow_unload_unit_${version} PRIVATE include)
            target_compile_definitions(grow_unload_unit_${version} PRIVATE
                UNIT_VERSION=${version} MATCHABLE_UNLOADABLE)
            if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
                target_compile_options(grow_unload_unit_${version} PRIVATE -fno-gnu-unique)
            endif()
            add_dependencies(grow_unload grow_unload_unit_${version})
            install(TARGETS grow_unload_unit_${version} LIBRARY DESTINATION share/matchable/test/modules)
        endforeach()
    endif()

    add_matchable_test(escapable)
    add_matchable_test(test_ok)
    add_matchable_test(self_property)
    add_matchable_test(matchable)
    add_matchable_test(matchbox)
    add_matchable_test(observer)
    add_matchable_test(sorting)
    add_matchable_test(property_matchable)
    add_matchable_test(observer_notify)
    add_matchable_test(flags_equality)
    add_matchable_test(currently_set)
    add_matchable_test(matchbox_nil)
    add_matchable_test(property_access_no_alloc)
    add_matchable_test(type_no_alloc)
    add_matchable_test(bool_property)
    add_matchable_test(after_xlib_macros)
    add_matchable_test(match_strict)
    add_matchable_test(fwd_header)
    add_matchable_test(lookup_by_string)
    # again with char signed and unsigned, so the order can't depend on the platform's char
    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        foreach(sign signed unsigned)
            add_executable(lookup_by_string_${sign}_char test/programs/lookup_by_string.cpp)
            target_include_directories(lookup_by_string_${sign}_char PRIVATE include test/include)
            target_compile_options(lookup_by_string_${sign}_char PRIVATE -f${sign}-char)
            install(TARGETS lookup_by_string_${sign}_char RUNTIME DESTINATION share/matchable/test/programs)
        endforeach()
    endif()
    add_matchable_test(matchable_maker matchablemaker_static)
    add_matchable_test(matchable_maker_index matchablemaker_static)
    add_matchable_test(matchable_maker_scale matchablemaker_static)
    if(SANITIZE)
        target_compile_definitions(matchable_maker_scale PRIVATE MATCHABLE_TEST_SANITIZED)
    endif()
    add_matchable_test(matchable_maker_text matchablemaker_static)
    # MatchableMaker saves a header during the build, which matchable_maker_generated compiles and checks
    add_executable(matchable_maker_generate test/programs/matchable_maker_generated/generate.cpp)
    target_include_directories(matchable_maker_generate PRIVATE include)
    target_link_libraries(matchable_maker_generate PRIVATE matchablemaker_static)
    set(generated_dir ${PROJECT_BINARY_DIR}/generated_headers)
    add_custom_command(
        OUTPUT ${generated_dir}/matchable_maker_generated.h
        COMMAND ${CMAKE_COMMAND} -E make_directory ${generated_dir}
        COMMAND matchable_maker_generate ${generated_dir}/matchable_maker_generated.h
        DEPENDS matchable_maker_generate
    )
    add_executable(matchable_maker_generated test/programs/matchable_maker_generated/main.cpp
        ${generated_dir}/matchable_maker_generated.h)
    target_include_directories(matchable_maker_generated PRIVATE include test/include ${generated_dir})
    install(TARGETS matchable_maker_generated RUNTIME DESTINATION share/matchable/test/programs)
    add_matchable_test(version)
    add_matchable_test(sortkey)
    target_compile_definitions(version PRIVATE
        CMAKE_VERSION_MAJOR=${matchable_VERSION_MAJOR}
        CMAKE_VERSION_MINOR=${matchable_VERSION_MINOR}
        CMAKE_VERSION_PATCH=${matchable_VERSION_PATCH}
    )
    if(NOT OMIT_BY_INDEX)
        add_matchable_test(cards)
        add_matchable_test(matchable_usage)
        add_matchable_test(relationships)
        add_matchable_test(max_variants)
    endif()
endif()
############################################################################################################



####### libmatchable #######################################################################################
add_library(matchablemaker_shared SHARED src/MatchableMaker.cpp)
install(
    TARGETS matchablemaker_shared
    DESTINATION lib/matchable
    EXPORT matchable
)

add_library(matchablemaker_static STATIC src/MatchableMaker.cpp)
install(
    TARGETS matchablemaker_static
    DESTINATION lib/matchable
    EXPORT matchable
)
############################################################################################################



####### play nice with others ##############################################################################
install(EXPORT matchable FILE matchable.cmake DESTINATION lib/matchable/cmake)

include(CMakePackageConfigHelpers)

configure_package_config_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/config.cmake.in
    "${CMAKE_CURRENT_BINARY_DIR}/matchable-config.cmake"
    INSTALL_DESTINATION "lib/matchable/cmake"
    NO_SET_AND_CHECK_MACRO
    NO_CHECK_REQUIRED_COMPONENTS_MACRO
)

write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/matchable-config-version.cmake"
    VERSION "${matchable_VERSION_MAJOR}.${matchable_VERSION_MINOR}.${matchable_VERSION_PATCH}"
    COMPATIBILITY SameMajorVersion
)

install(
    FILES
    ${CMAKE_CURRENT_BINARY_DIR}/matchable-config.cmake
    ${CMAKE_CURRENT_BINARY_DIR}/matchable-config-version.cmake
    DESTINATION lib/matchable/cmake
)
############################################################################################################
