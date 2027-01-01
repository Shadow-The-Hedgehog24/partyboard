cmake_minimum_required(VERSION 3.25)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 20)

# obtain revision info from git
find_package(Git)
if (GIT_FOUND)
    # make sure version information gets re-run when the current Git HEAD changes
    execute_process(WORKING_DIRECTORY ${CMAKE_SOURCE_DIR} COMMAND ${GIT_EXECUTABLE} rev-parse --git-path HEAD
            OUTPUT_VARIABLE partyboard_git_head_filename
            OUTPUT_STRIP_TRAILING_WHITESPACE)
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${partyboard_git_head_filename}")

    execute_process(WORKING_DIRECTORY ${CMAKE_SOURCE_DIR} COMMAND ${GIT_EXECUTABLE} rev-parse --symbolic-full-name HEAD
            OUTPUT_VARIABLE partyboard_git_head_symbolic
            OUTPUT_STRIP_TRAILING_WHITESPACE)
    execute_process(WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
            COMMAND ${GIT_EXECUTABLE} rev-parse --git-path ${partyboard_git_head_symbolic}
            OUTPUT_VARIABLE partyboard_git_head_symbolic_filename
            OUTPUT_STRIP_TRAILING_WHITESPACE)
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${partyboard_git_head_symbolic_filename}")

    # defines PARTY_BOARD_WC_REVISION
    execute_process(WORKING_DIRECTORY ${CMAKE_SOURCE_DIR} COMMAND ${GIT_EXECUTABLE} rev-parse HEAD
            OUTPUT_VARIABLE PARTY_BOARD_WC_REVISION
            OUTPUT_STRIP_TRAILING_WHITESPACE)
    # defines PARTY_BOARD_WC_DESCRIBE
    execute_process(WORKING_DIRECTORY ${CMAKE_SOURCE_DIR} COMMAND ${GIT_EXECUTABLE} describe --tags --long --dirty --match "v*"
            OUTPUT_VARIABLE PARTY_BOARD_WC_DESCRIBE
            OUTPUT_STRIP_TRAILING_WHITESPACE)

    # remove the git hash, then collapse a clean "-0" suffix only
    string(REGEX REPLACE "-[^-]+(-dirty|)$" "\\1" PARTY_BOARD_WC_DESCRIBE "${PARTY_BOARD_WC_DESCRIBE}")
    string(REGEX REPLACE "-0$" "" PARTY_BOARD_WC_DESCRIBE "${PARTY_BOARD_WC_DESCRIBE}")

    # defines PARTY_BOARD_WC_BRANCH
    execute_process(WORKING_DIRECTORY ${CMAKE_SOURCE_DIR} COMMAND ${GIT_EXECUTABLE} rev-parse --abbrev-ref HEAD
            OUTPUT_VARIABLE PARTY_BOARD_WC_BRANCH
            OUTPUT_STRIP_TRAILING_WHITESPACE)
    # defines PARTY_BOARD_WC_DATE
    execute_process(WORKING_DIRECTORY ${CMAKE_SOURCE_DIR} COMMAND ${GIT_EXECUTABLE} log -1 --format=%ad
            OUTPUT_VARIABLE PARTY_BOARD_WC_DATE
            OUTPUT_STRIP_TRAILING_WHITESPACE)
else ()
    message(STATUS "Unable to find git, commit information will not be available")
endif ()

if (PARTY_BOARD_WC_DESCRIBE MATCHES "^v([0-9]+)\\.([0-9]+)\\.([0-9]+)(-([0-9]+).*)?$")
    set(PARTY_BOARD_SHORT_VERSION_STRING "${CMAKE_MATCH_1}.${CMAKE_MATCH_2}.${CMAKE_MATCH_3}")
    if (CMAKE_MATCH_5)
        set(PARTY_BOARD_VERSION_STRING "${PARTY_BOARD_SHORT_VERSION_STRING}.${CMAKE_MATCH_5}")
    else ()
        set(PARTY_BOARD_VERSION_STRING "${PARTY_BOARD_SHORT_VERSION_STRING}.0")
    endif ()
else ()
    set(PARTY_BOARD_WC_DESCRIBE "UNKNOWN-VERSION")
    set(PARTY_BOARD_VERSION_STRING "0.0.0.0")
    set(PARTY_BOARD_SHORT_VERSION_STRING "0.0.0")
endif ()

# Add version information to CI environment variables
if(DEFINED ENV{GITHUB_ENV})
    file(APPEND "$ENV{GITHUB_ENV}" "PARTY_BOAD_VERSION=${PARTY_BOARD_WC_DESCRIBE}\n")
    file(APPEND "$ENV{GITHUB_ENV}" "PARTY_BOARD_VERSION=${PARTY_BOARD_WC_DESCRIBE}\n")
endif()

message(STATUS "Party Board version set to ${PARTY_BOARD_WC_DESCRIBE}")
message(STATUS "Build type: ${CMAKE_BUILD_TYPE}")
project(partyboard LANGUAGES C CXX VERSION ${PARTY_BOARD_VERSION_STRING})
if (APPLE)
    enable_language(OBJC)
endif ()
if (APPLE AND NOT TVOS AND CMAKE_SYSTEM_NAME STREQUAL tvOS)
    # ios.toolchain.cmake hack for SDL
    set(TVOS ON)
    set(IOS OFF)
endif ()

if(APPLE AND NOT CMAKE_OSX_SYSROOT)
    # If the Xcode SDK is lagging behind system version, CMake needs this done first
    execute_process(COMMAND xcrun --sdk macosx --show-sdk-path
            OUTPUT_VARIABLE CMAKE_OSX_SYSROOT
            OUTPUT_STRIP_TRAILING_WHITESPACE)
endif()

# Aurora doesn't have prebuilts for x86_64 macOS and arm64 Windows yet
if (APPLE AND CMAKE_OSX_ARCHITECTURES STREQUAL "x86_64")
    set(AURORA_DAWN_PROVIDER "vendor" CACHE STRING "Dawn provider" FORCE)
endif ()

set_property(GLOBAL PROPERTY USE_FOLDERS ON)
set_property(GLOBAL PROPERTY PREDEFINED_TARGETS_FOLDER "_cmake")

include(FetchContent)

FetchContent_Declare(json
        URL https://github.com/nlohmann/json/releases/download/v3.12.0/json.tar.xz
        URL_HASH SHA256=42f6e95cad6ec532fd372391373363b62a14af6d771056dbfc86160e6dfff7aa
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(json)

set(VERSION 1)
set(PARTY_BOARD_BUNDLE_NAME PartyBoard)
set(PARTY_BOARD_BUNDLE_IDENTIFIER com.mariopartyrd.partyboard)
set(PARTY_BOARD_COMPANY_NAME "Mario Party R&D")
set(PARTY_BOARD_FILE_DESCRIPTION "Ultimate Mario Party 4 - Party Board")
set(PARTY_BOARD_PRODUCT_NAME "PartyBoard")
set(PARTY_BOARD_COPYRIGHT "Copyright (C) Mario Party R&D contributors")

option(USE_ASAN "Enable address sanitization" OFF)
option(SKIP_HU_ALLOC "Skip the game's built in allocator" OFF)
option(RUNTIME_SANITIZE "Runtime (stack) sanitization" OFF)

set(USE_ASAN OFF CACHE BOOL "Disable ASan" FORCE)
set(AURORA_ENABLE_DVD ON)
set(AURORA_ENABLE_RMLUI ON CACHE BOOL "Enable RmlUi UI support" FORCE)
set(RUNTIME_SANITIZE OFF)
set(SKIP_HU_ALLOC OFF CACHE BOOL "Skip the built in allocator" FORCE)

# Ensure M_PI and standard math constants are always visible across C11/C++20 TUs
add_compile_definitions(_USE_MATH_DEFINES)

# Set build type to RelWithDebInfo if not specified
if (NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE RelWithDebInfo)
endif ()

if ((CMAKE_SYSTEM_NAME STREQUAL Linux) OR APPLE)
    set(CMAKE_INSTALL_RPATH "$ORIGIN")
    set(CMAKE_BUILD_RPATH "$ORIGIN")
elseif (MSVC)
    add_compile_options(/bigobj)
    add_compile_definitions(_CRT_SECURE_NO_WARNINGS WIN32_LEAN_AND_MEAN NOMINMAX)
endif ()

add_subdirectory(extern/aurora EXCLUDE_FROM_ALL)
add_subdirectory(extern/musyx EXCLUDE_FROM_ALL)
set_target_properties(musyx PROPERTIES POSITION_INDEPENDENT_CODE ON)

include(extern/aurora/cmake/AuroraCopyRuntimeDLLs.cmake)

configure_file(${CMAKE_SOURCE_DIR}/version.h.in ${CMAKE_BINARY_DIR}/partyboard_version.h)
include(files.cmake)

source_group("Game" FILES ${GAME_FILES})
source_group("Port" FILES ${PORT_FILES})

set(PARTYBOARD_MSVC_WARN_FLAGS
    /wd4244 # implicit narrowing conversion
    /wd4101 # unreferenced local variable
    /wd4102 # unreferenced label
    /wd4305 # truncation
    /wd4018 # signed/unsigned mismatch
    /wd4996 # unsafe sprintf, etc
    /wd4146 # unary minus operator applied to unsigned type
    /wd4552 # result of expression not used
    /wd4553 # result of expression not used: == vs =
    /wd4113 # function pointer parameter list mismatch
    /wd4068 # unknown pragma
)

add_library(dol SHARED ${GAME_FILES} ${PORT_FILES} extern/libco/libco.c)
set_target_properties(dol PROPERTIES
    C_VISIBILITY_PRESET default
    CXX_VISIBILITY_PRESET default
    WINDOWS_EXPORT_ALL_SYMBOLS ON
)
target_compile_definitions(dol PRIVATE
    TARGET_PC
    NON_MATCHING
    OPTIMIZED_TEXTURE_LOADING
    BYTESWAPPING
    TARGET_DOL
    VERSION=${VERSION}
    MUSY_VERSION_MAJOR=1
    MUSY_VERSION_MINOR=5
    MUSY_VERSION_PATCH=4
)
target_include_directories(dol PRIVATE
    ${CMAKE_SOURCE_DIR}
    include
    extern
    extern/aurora/include
    extern/aurora/include/dolphin
    ${CMAKE_BINARY_DIR}
)
target_link_libraries(dol PUBLIC
    aurora::core
    aurora::card
    aurora::dvd
    aurora::gx
    aurora::mtx
    aurora::os
    aurora::si
    aurora::vi
    aurora::pad
    musyx
    absl::flat_hash_map
    nlohmann_json::nlohmann_json
    fmt::fmt
    rmlui_debugger
)
if (WIN32)
    target_link_libraries(dol PRIVATE ws2_32)
    if (USE_ASAN)
        target_compile_definitions(dol PRIVATE USE_ASAN)
        set_source_files_properties(${GAME_FILES} PROPERTIES COMPILE_OPTIONS "-fsanitize=address")
    endif ()
    if (SKIP_HU_ALLOC)
        target_compile_definitions(dol PRIVATE SKIP_HU_ALLOC)
    endif ()
endif ()
if (MSVC)
    # Merged by WINDOWS_EXPORT_ALL_SYMBOLS ON to export Aurora/Dolphin SDK functions from dol.dll
    target_sources(dol PRIVATE ${CMAKE_SOURCE_DIR}/dol.def)
    target_compile_options(dol PRIVATE ${PARTYBOARD_MSVC_WARN_FLAGS})
    if (NOT USE_ASAN AND RUNTIME_SANITIZE)
        target_compile_options(dol PRIVATE "/GS" "/RTC1")
    endif ()
endif ()

if (ANDROID)
    add_library(partyboard SHARED src/port/entry.cpp)
    set_target_properties(partyboard PROPERTIES OUTPUT_NAME main)
else ()
    add_executable(partyboard src/port/entry.cpp)
endif ()
target_compile_definitions(partyboard PRIVATE TARGET_PC NON_MATCHING VERSION=${VERSION})
target_include_directories(partyboard PRIVATE include ${CMAKE_BINARY_DIR})
target_link_libraries(partyboard PRIVATE dol aurora::main)
aurora_copy_runtime_dlls(partyboard dol)

list(APPEND BINARY_TARGETS partyboard dol)

# Build shared static PIC helper libraries once per era
function(partyboard_add_era_lib lib_name folder_inc)
    cmake_parse_arguments(ERA "" "" "SOURCES;EXTRA_DEFS" ${ARGN})
    add_library(${lib_name} STATIC ${ERA_SOURCES})
    set_target_properties(${lib_name} PROPERTIES POSITION_INDEPENDENT_CODE ON)
    target_compile_definitions(${lib_name} PRIVATE
        TARGET_PC
        NON_MATCHING
        OPTIMIZED_TEXTURE_LOADING
        BYTESWAPPING
        VERSION=${VERSION}
        MUSY_VERSION_MAJOR=1
        MUSY_VERSION_MINOR=5
        MUSY_VERSION_PATCH=4
        ${ERA_EXTRA_DEFS}
    )
    target_include_directories(${lib_name} PRIVATE
        ${CMAKE_SOURCE_DIR}
        ${CMAKE_SOURCE_DIR}/${folder_inc}
        include
        extern
        extern/aurora/include
        extern/aurora/include/dolphin
        ${CMAKE_BINARY_DIR}
    )
    target_link_libraries(${lib_name} PRIVATE musyx aurora::mtx aurora::gx)
    if (MSVC)
        target_compile_options(${lib_name} PRIVATE ${PARTYBOARD_MSVC_WARN_FLAGS})
    endif ()
    foreach (_src IN LISTS ERA_SOURCES)
        if (_src MATCHES "^src/REL/mp6/lib/m6_.*\\.c$")
            if (MSVC)
                set_property(SOURCE ${_src} APPEND PROPERTY COMPILE_OPTIONS "/O1")
            else ()
                set_property(SOURCE ${_src} APPEND PROPERTY COMPILE_OPTIONS "-O1" "-g0")
            endif ()
        endif ()
    endforeach ()
endfunction()

partyboard_add_era_lib(n64lib src/REL/n64lib SOURCES ${N64LIB_FILES} EXTRA_DEFS N64_HAS_MP12MOT_DIRS)
partyboard_add_era_lib(mp3lib src/REL/mp3/lib SOURCES ${MP3LIB_FILES})
partyboard_add_era_lib(mp5lib src/REL/mp5/lib SOURCES ${MP5LIB_FILES})
partyboard_add_era_lib(mp6lib src/REL/mp6/lib SOURCES ${MP6LIB_FILES})
partyboard_add_era_lib(mp7lib src/REL/mp7/lib SOURCES ${MP7LIB_FILES})
partyboard_add_era_lib(mp10lib src/REL/mp10/lib SOURCES ${MP10LIB_FILES})

# Helper to register each of the 544 REL shared modules
function(partyboard_add_rel target_name)
    cmake_parse_arguments(REL "" "FOLDER;ERA_LIB" "SOURCES;EXTRA_DEFS;EXTRA_INCS" ${ARGN})

    set(_has_epilog FALSE)
    foreach (_src IN LISTS REL_SOURCES)
        if (_src MATCHES "^src/REL/mp[567]/.+_bowser\\.c$")
            set_property(SOURCE ${_src} PROPERTY LANGUAGE CXX)
            if (MSVC)
                set_property(SOURCE ${_src} APPEND PROPERTY COMPILE_OPTIONS "/EHsc")
            else ()
                set_property(SOURCE ${_src} APPEND PROPERTY COMPILE_OPTIONS "-Wno-write-strings")
            endif ()
            if (_src MATCHES "^src/REL/mp6/.+_bowser\\.c$")
                set_property(SOURCE ${_src} APPEND PROPERTY COMPILE_DEFINITIONS "MP6_BOWSER_PORT")
            endif ()
        endif ()
        if (_src MATCHES "_recomp\\.c$")
            if (MSVC)
                set_property(SOURCE ${_src} APPEND PROPERTY COMPILE_OPTIONS "/O1")
            else ()
                set_property(SOURCE ${_src} APPEND PROPERTY COMPILE_OPTIONS "-O1" "-g0")
            endif ()
        endif ()
        if (_src MATCHES "_(prize|result)\\.c$")
            set(_has_epilog TRUE)
        endif ()
    endforeach ()

    add_library(${target_name} SHARED ${REL_SOURCES})
    if (USE_ASAN)
        set_source_files_properties(${REL_SOURCES} PROPERTIES COMPILE_OPTIONS "-fsanitize=address")
        target_compile_definitions(${target_name} PRIVATE USE_ASAN)
    endif ()

    target_compile_definitions(${target_name} PRIVATE
        TARGET_PC
        OPTIMIZED_TEXTURE_LOADING
        BYTESWAPPING
        NON_MATCHING
        VERSION=${VERSION}
        MUSY_VERSION_MAJOR=1
        MUSY_VERSION_MINOR=5
        MUSY_VERSION_PATCH=4
        ${REL_EXTRA_DEFS}
    )

    set(_extra_inc_dirs "")
    foreach (_inc IN LISTS REL_EXTRA_INCS)
        list(APPEND _extra_inc_dirs "${CMAKE_SOURCE_DIR}/${_inc}")
    endforeach ()

    target_include_directories(${target_name} PRIVATE
        ${CMAKE_SOURCE_DIR}
        ${CMAKE_SOURCE_DIR}/${REL_FOLDER}
        ${_extra_inc_dirs}
        include
        extern
        extern/aurora/include
        extern/aurora/include/dolphin
        ${CMAKE_BINARY_DIR}
    )

    if (MSVC)
        set_target_properties(${target_name} PROPERTIES LINK_FLAGS "/EXPORT:ObjectSetup")
        target_compile_options(${target_name} PRIVATE ${PARTYBOARD_MSVC_WARN_FLAGS})
        if (NOT USE_ASAN AND RUNTIME_SANITIZE)
            target_compile_options(${target_name} PRIVATE "/GS" "/RTC1")
        endif ()
    elseif (NOT WIN32)
        if (APPLE)
            target_link_options(${target_name} PRIVATE "LINKER:-exported_symbols_list,${CMAKE_CURRENT_SOURCE_DIR}/rel_symbols.txt")
            if (_has_epilog)
                target_link_options(${target_name} PRIVATE "LINKER:-exported_symbol,_ModuleEpilog")
            endif ()
        else ()
            target_link_options(${target_name} PRIVATE "LINKER:--version-script=${CMAKE_CURRENT_SOURCE_DIR}/rel.map")
        endif ()
        set_target_properties(${target_name} PROPERTIES PREFIX "")
    endif ()

    if (REL_ERA_LIB)
        target_link_libraries(${target_name} PRIVATE ${REL_ERA_LIB} dol musyx aurora::mtx aurora::gx)
    else ()
        target_link_libraries(${target_name} PRIVATE dol musyx aurora::mtx aurora::gx)
    endif ()

    add_dependencies(partyboard ${target_name})

    set(_bins ${BINARY_TARGETS})
    list(APPEND _bins ${target_name})
    set(BINARY_TARGETS "${_bins}" PARENT_SCOPE)
endfunction()

partyboard_register_all_rels()

list(LENGTH BINARY_TARGETS _total_binary_targets)
message(STATUS "Registered ${_total_binary_targets} binary targets (partyboard + dol + 544 RELs)")

if (ANDROID)
    # SDLActivity loads SDL_main via dlsym on Android. Since aurora::main is a static
    # archive, force an undefined reference so the linker keeps the SDL_main object.
    target_link_options(partyboard PRIVATE "-Wl,-u,SDL_main")
endif ()

if (NOT APPLE)
    add_custom_command(TARGET partyboard POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_SOURCE_DIR}/res"
            "$<TARGET_FILE_DIR:partyboard>/res"
            COMMENT "Copying resources"
    )
endif ()

if (WIN32)
    set(PARTY_BOARD_WINDOWS_RESOURCE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/platforms/windows)
    set(PARTY_BOARD_WINDOWS_ICON_PNG ${CMAKE_CURRENT_SOURCE_DIR}/res/icon.png)
    set(PARTY_BOARD_WINDOWS_ICON_ICO ${CMAKE_CURRENT_BINARY_DIR}/partyboard.ico)
    set(PARTY_BOARD_WINDOWS_RC ${CMAKE_CURRENT_BINARY_DIR}/partyboard.rc)
    set(PARTY_BOARD_WINDOWS_MANIFEST ${CMAKE_CURRENT_BINARY_DIR}/partyboard.manifest)

    add_custom_command(
            OUTPUT ${PARTY_BOARD_WINDOWS_ICON_ICO}
            COMMAND powershell -ExecutionPolicy Bypass -File
            ${PARTY_BOARD_WINDOWS_RESOURCE_DIR}/Create-IcoFromPng.ps1
            -InputPng ${PARTY_BOARD_WINDOWS_ICON_PNG}
            -OutputIco ${PARTY_BOARD_WINDOWS_ICON_ICO}
            DEPENDS ${PARTY_BOARD_WINDOWS_ICON_PNG} ${PARTY_BOARD_WINDOWS_RESOURCE_DIR}/Create-IcoFromPng.ps1
            VERBATIM
            COMMENT "Generating Windows icon"
    )

    configure_file(${PARTY_BOARD_WINDOWS_RESOURCE_DIR}/partyboard.manifest.in ${PARTY_BOARD_WINDOWS_MANIFEST} @ONLY)
    configure_file(${PARTY_BOARD_WINDOWS_RESOURCE_DIR}/partyboard.rc.in ${PARTY_BOARD_WINDOWS_RC} @ONLY)

    target_sources(partyboard PRIVATE ${PARTY_BOARD_WINDOWS_ICON_ICO} ${PARTY_BOARD_WINDOWS_RC})

    if (MSVC)
        target_link_options(partyboard PRIVATE /MANIFEST:NO)
    endif ()
endif ()

if (APPLE)
    if (IOS)
        set(PARTY_BOARD_RESOURCE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/platforms/ios)
    elseif (TVOS)
        set(PARTY_BOARD_RESOURCE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/platforms/tvos)
    else ()
        set(PARTY_BOARD_RESOURCE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/platforms/macos)
    endif ()
    set(PARTY_BOARD_INFO_PLIST ${PARTY_BOARD_RESOURCE_DIR}/Info.plist.in)
    file(GLOB_RECURSE PARTY_BOARD_RESOURCE_FILES
            "${PARTY_BOARD_RESOURCE_DIR}/Assets.car"
            "${PARTY_BOARD_RESOURCE_DIR}/Base.lproj/*"
            "${PARTY_BOARD_RESOURCE_DIR}/PartyBoard.icns")
    file(GLOB_RECURSE PARTY_BOARD_APP_RESOURCE_FILES "${CMAKE_CURRENT_SOURCE_DIR}/res/*")
    target_sources(partyboard PRIVATE ${PARTY_BOARD_RESOURCE_FILES})
    target_sources(partyboard PRIVATE ${PARTY_BOARD_APP_RESOURCE_FILES})
    foreach (FILE ${PARTY_BOARD_RESOURCE_FILES})
        file(RELATIVE_PATH NEW_FILE "${PARTY_BOARD_RESOURCE_DIR}" ${FILE})
        get_filename_component(NEW_FILE_PATH ${NEW_FILE} DIRECTORY)
        set_property(SOURCE ${FILE} PROPERTY MACOSX_PACKAGE_LOCATION "Resources/${NEW_FILE_PATH}")
    endforeach ()
    foreach (FILE ${PARTY_BOARD_APP_RESOURCE_FILES})
        file(RELATIVE_PATH NEW_FILE "${CMAKE_CURRENT_SOURCE_DIR}" ${FILE})
        get_filename_component(NEW_FILE_PATH ${NEW_FILE} DIRECTORY)
        set_property(SOURCE ${FILE} PROPERTY MACOSX_PACKAGE_LOCATION "Resources/${NEW_FILE_PATH}")
    endforeach ()
    set_target_properties(
            partyboard PROPERTIES
            MACOSX_BUNDLE TRUE
            MACOSX_BUNDLE_BUNDLE_NAME ${PARTY_BOARD_BUNDLE_NAME}
            MACOSX_BUNDLE_GUI_IDENTIFIER ${PARTY_BOARD_BUNDLE_IDENTIFIER}
            MACOSX_BUNDLE_BUNDLE_VERSION ${PARTY_BOARD_VERSION_STRING}
            MACOSX_BUNDLE_SHORT_VERSION_STRING ${PARTY_BOARD_SHORT_VERSION_STRING}
            MACOSX_BUNDLE_INFO_PLIST ${PARTY_BOARD_INFO_PLIST}
            OUTPUT_NAME PartyBoard
            XCODE_ATTRIBUTE_CODE_SIGNING_ALLOWED "YES"
            XCODE_ATTRIBUTE_CODE_SIGNING_REQUIRED "YES"
    )
endif ()

if (IOS)
    find_library(UIKIT_FRAMEWORK UIKit REQUIRED)
    find_library(UNIFORM_TYPE_IDENTIFIERS_FRAMEWORK UniformTypeIdentifiers REQUIRED)
    target_sources(partyboard PRIVATE src/port/ios/FileSelectDialog.m)
    set_source_files_properties(src/port/ios/FileSelectDialog.m PROPERTIES COMPILE_FLAGS -fobjc-arc)
    target_link_libraries(partyboard PRIVATE ${UIKIT_FRAMEWORK} ${UNIFORM_TYPE_IDENTIFIERS_FRAMEWORK})
endif ()


# Packaging logic
function(get_target_output_name target result_var)
    get_target_property(output_name ${target} OUTPUT_NAME)
    if (NOT output_name)
        set(${result_var} "${target}" PARENT_SCOPE)
    else ()
        set(${result_var} "${output_name}" PARENT_SCOPE)
    endif ()
endfunction()

function(get_target_prefix target result_var)
    set(${result_var} "" PARENT_SCOPE)
    if (APPLE)
        get_target_property(is_bundle ${target} MACOSX_BUNDLE)
        if (is_bundle)
            get_target_output_name(${target} output_name)
            if (CMAKE_SYSTEM_NAME STREQUAL Darwin)
                set(${result_var} "${output_name}.app/Contents/MacOS/" PARENT_SCOPE)
            else ()
                set(${result_var} "${output_name}.app/" PARENT_SCOPE)
            endif ()
        endif ()
    endif ()
endfunction()

set(EXTRA_TARGETS "")
if (TARGET crashpad_handler)
    list(APPEND EXTRA_TARGETS crashpad_handler)
endif ()

install(TARGETS ${BINARY_TARGETS} ${EXTRA_TARGETS} DESTINATION ${CMAKE_INSTALL_PREFIX})
aurora_install_runtime_dlls(partyboard ${CMAKE_INSTALL_PREFIX})

if (NOT APPLE)
    install(DIRECTORY ${CMAKE_SOURCE_DIR}/res DESTINATION ${CMAKE_INSTALL_PREFIX})
endif ()

if (CMAKE_BUILD_TYPE STREQUAL Debug)
    set(DEBUG_FILES_LIST "")
    foreach (target IN LISTS BINARY_TARGETS EXTRA_TARGETS)
        get_target_output_name(${target} output_name)
        if (WIN32)
            install(FILES $<TARGET_PDB_FILE:${target}> DESTINATION ${CMAKE_INSTALL_PREFIX} OPTIONAL)
        elseif (APPLE)
            get_target_prefix(${target} target_prefix)
            install(CODE "execute_process(WORKING_DIRECTORY \"${CMAKE_INSTALL_PREFIX}\" COMMAND rm -fr \"$<TARGET_FILE_NAME:${target}>.dSYM\")")
            install(CODE "execute_process(WORKING_DIRECTORY \"${CMAKE_INSTALL_PREFIX}\" COMMAND dsymutil \"${target_prefix}$<TARGET_FILE_NAME:${target}>\")")
            install(CODE "execute_process(WORKING_DIRECTORY \"${CMAKE_INSTALL_PREFIX}\" COMMAND strip -S \"${target_prefix}$<TARGET_FILE_NAME:${target}>\")")
            if (NOT target_prefix STREQUAL "")
                install(CODE "execute_process(WORKING_DIRECTORY \"${CMAKE_INSTALL_PREFIX}\" COMMAND mv \"${target_prefix}$<TARGET_FILE_NAME:${target}>.dSYM\" .)")
            endif ()
        elseif (UNIX)
            get_target_prefix(${target} target_prefix)
            install(CODE "execute_process(WORKING_DIRECTORY \"${CMAKE_INSTALL_PREFIX}\" COMMAND objcopy --only-keep-debug \"${target_prefix}$<TARGET_FILE_NAME:${target}>\" \"${target_prefix}$<TARGET_FILE_NAME:${target}>.dbg\")")
            install(CODE "execute_process(WORKING_DIRECTORY \"${CMAKE_INSTALL_PREFIX}\" COMMAND objcopy --strip-debug --add-gnu-debuglink=$<TARGET_FILE_NAME:${target}>.dbg \"${target_prefix}$<TARGET_FILE_NAME:${target}>\")")
        endif ()
        list(APPEND DEBUG_FILES_LIST "${output_name}")
    endforeach ()
    if(DEFINED ENV{GITHUB_ENV})
        if (WIN32)
            list(TRANSFORM DEBUG_FILES_LIST APPEND ".pdb")
            list(JOIN DEBUG_FILES_LIST " " DEBUG_FILES)
            install(CODE "execute_process(WORKING_DIRECTORY \"${CMAKE_INSTALL_PREFIX}\" COMMAND 7z a -t7z \"${CMAKE_INSTALL_PREFIX}/debug.7z\" ${DEBUG_FILES})")
        elseif (APPLE)
            list(TRANSFORM DEBUG_FILES_LIST APPEND ".dSYM")
            list(JOIN DEBUG_FILES_LIST " " DEBUG_FILES)
            install(CODE "execute_process(WORKING_DIRECTORY \"${CMAKE_INSTALL_PREFIX}\" COMMAND tar acfv \"${CMAKE_INSTALL_PREFIX}/debug.tar.xz\" ${DEBUG_FILES})")
        elseif (UNIX)
            list(TRANSFORM DEBUG_FILES_LIST APPEND ".dbg")
            list(JOIN DEBUG_FILES_LIST " " DEBUG_FILES)
            install(CODE "execute_process(WORKING_DIRECTORY \"${CMAKE_INSTALL_PREFIX}\" COMMAND tar -I \"xz -9 -T0\" -cvf \"${CMAKE_INSTALL_PREFIX}/debug.tar.xz\" ${DEBUG_FILES})")
        endif ()
    endif ()
endif ()
foreach (target IN LISTS BINARY_TARGETS)
    get_target_prefix(${target} target_prefix)
    foreach (extra_target IN LISTS EXTRA_TARGETS)
        get_target_prefix(${extra_target} extra_prefix)
        if (NOT "${target_prefix}" STREQUAL "${extra_prefix}")
            # Copy extra target to target prefix
            install(CODE "execute_process(WORKING_DIRECTORY \"${CMAKE_INSTALL_PREFIX}\" COMMAND cp \"${extra_prefix}$<TARGET_FILE_NAME:${extra_target}>\" \"${target_prefix}$<TARGET_FILE_NAME:${extra_target}>\")")
        endif ()
    endforeach ()
endforeach ()
