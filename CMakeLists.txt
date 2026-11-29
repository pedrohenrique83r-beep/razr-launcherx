# RAZR Launcher - CMake Build System
# Compatible with OpenOrbis PS4 Toolchain and native compilation

cmake_minimum_required(VERSION 3.16)
project(RAZR_Launcher VERSION 1.0.0 LANGUAGES C CXX)

# =============================================================================
# BUILD CONFIGURATION
# =============================================================================

# Build types
set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_CXX_STANDARD_REQUIRED ON)



# Default build type
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

# =============================================================================
# PLATFORM DETECTION AND TOOLCHAIN SETUP
# =============================================================================

# Check for OpenOrbis toolchain
if(DEFINED ENV{OPENORBIS_TOOLCHAIN_ROOT})
    message(STATUS "OpenOrbis toolchain found at: $ENV{OPENORBIS_TOOLCHAIN_ROOT}")
    set(OPENORBIS_ROOT $ENV{OPENORBIS_TOOLCHAIN_ROOT})
    set(PS4_TARGET TRUE)
else()
    message(STATUS "OpenOrbis toolchain not found in environment. Checking default locations...")
    # Common installation paths
    set(OPENORBIS_CANDIDATES
        "/opt/openorbis"
        "/usr/local/openorbis"
        "${CMAKE_SOURCE_DIR}/../openorbis"
        "${CMAKE_SOURCE_DIR}/toolchain"
    )
    foreach(path ${OPENORBIS_CANDIDATES})
        if(EXISTS "${path}/bin/orbis-clang")
            set(OPENORBIS_ROOT "${path}")
            set(PS4_TARGET TRUE)
            message(STATUS "Found OpenOrbis toolchain at: ${path}")
            break()
        endif()
    endforeach()
endif()

if(PS4_TARGET)
    message(STATUS "Building for PS4 (OpenOrbis)")
    # PS4-specific settings
    set(CMAKE_SYSTEM_NAME "PS4")
    set(CMAKE_SYSTEM_PROCESSOR "x86_64")
    
    # Toolchain paths
    set(CMAKE_C_COMPILER "${OPENORBIS_ROOT}/bin/orbis-clang")
    set(CMAKE_CXX_COMPILER "${OPENORBIS_ROOT}/bin/orbis-clang++")
    set(CMAKE_AR "${OPENORBIS_ROOT}/bin/orbis-ar")
    set(CMAKE_RANLIB "${OPENORBIS_ROOT}/bin/orbis-ranlib")
    set(CMAKE_STRIP "${OPENORBIS_ROOT}/bin/orbis-strip")
    set(CMAKE_OBJCOPY "${OPENORBIS_ROOT}/bin/orbis-objcopy")
    
    # PS4 SDK paths
    set(PS4_SDK_ROOT "${OPENORBIS_ROOT}/target")
    set(CMAKE_FIND_ROOT_PATH "${PS4_SDK_ROOT}")
    set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
    set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
    set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
    set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)
    
    # PS4 compiler flags
    set(PS4_C_FLAGS "-target x86_64-scei-ps4 -fPIC -O2 -pipe -fno-strict-aliasing")
    set(PS4_CXX_FLAGS "${PS4_C_FLAGS} -fno-rtti -fno-exceptions")
    set(PS4_LINK_FLAGS "-target x86_64-scei-ps4 -Wl,--gc-sections")
    
    set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} ${PS4_C_FLAGS}")
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} ${PS4_CXX_FLAGS}")
    set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} ${PS4_LINK_FLAGS}")
    set(CMAKE_SHARED_LINKER_FLAGS "${CMAKE_SHARED_LINKER_FLAGS} ${PS4_LINK_FLAGS}")
    set(CMAKE_MODULE_LINKER_FLAGS "${CMAKE_MODULE_LINKER_FLAGS} ${PS4_LINK_FLAGS}")
    
    # PS4 libraries
    set(PS4_LIBS "SceLibKernel_stub SceLibc_stub SceLibm_stub ScePthread_stub SceGnm_stub SceGnmDriver_stub SceVideoOut_stub SceAudioOut_stub ScePad_stub SceKeyboard_stub SceMouse_stub SceIme_stub SceCommonDialog_stub SceSystemService_stub SceUserService_stub SceSaveData_stub SceNotification_stub SceShare_stub SceWebBrowser_stub SceHttp_stub SceSsl_stub SceNet_stub SceNetCtl_stub SceUdcd_stub SceUsb_stub SceHid_stub ScePower_stub SceRtc_stub SceCdlg_stub SceAppUtil_stub")
    
else()
    message(STATUS "Building for native platform (development/testing)")
    # Native compilation flags (for testing on host)
    set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -Wall -Wextra -Wpedantic -O2 -g")
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra -Wpedantic -O2 -g -fno-rtti -fno-exceptions")
endif()

# =============================================================================
# OUTPUT DIRECTORIES
# =============================================================================

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)

# =============================================================================
# INCLUDE DIRECTORIES
# =============================================================================

include_directories(
    ${CMAKE_SOURCE_DIR}/src
    ${CMAKE_SOURCE_DIR}/src/core
    ${CMAKE_SOURCE_DIR}/src/ui
    ${CMAKE_SOURCE_DIR}/src/library
    ${CMAKE_SOURCE_DIR}/src/identification
    ${CMAKE_SOURCE_DIR}/src/manual_manager
    ${CMAKE_SOURCE_DIR}/src/launcher
    ${CMAKE_SOURCE_DIR}/src/themes
    ${CMAKE_SOURCE_DIR}/src/settings
    ${CMAKE_SOURCE_DIR}/src/storage
    ${CMAKE_SOURCE_DIR}/src/input
    ${CMAKE_SOURCE_DIR}/src/search
    ${CMAKE_SOURCE_DIR}/src/compatibility
    ${CMAKE_SOURCE_DIR}/src/utils
)

if(PS4_TARGET)
    include_directories(${PS4_SDK_ROOT}/include)
endif()

# =============================================================================
# SOURCE FILES
# =============================================================================

# Core sources
file(GLOB_RECURSE CORE_SOURCES
    ${CMAKE_SOURCE_DIR}/src/core/*.c
    ${CMAKE_SOURCE_DIR}/src/core/*.cpp
)

# UI sources
file(GLOB_RECURSE UI_SOURCES
    ${CMAKE_SOURCE_DIR}/src/ui/*.c
    ${CMAKE_SOURCE_DIR}/src/ui/*.cpp
)

# Library sources
file(GLOB_RECURSE LIBRARY_SOURCES
    ${CMAKE_SOURCE_DIR}/src/library/*.c
    ${CMAKE_SOURCE_DIR}/src/library/*.cpp
)

# Identification sources
file(GLOB_RECURSE IDENTIFICATION_SOURCES
    ${CMAKE_SOURCE_DIR}/src/identification/*.c
    ${CMAKE_SOURCE_DIR}/src/identification/*.cpp
)

# Manual Manager sources
file(GLOB_RECURSE MANUAL_MANAGER_SOURCES
    ${CMAKE_SOURCE_DIR}/src/manual_manager/*.c
    ${CMAKE_SOURCE_DIR}/src/manual_manager/*.cpp
)

# Launcher sources
file(GLOB_RECURSE LAUNCHER_SOURCES
    ${CMAKE_SOURCE_DIR}/src/launcher/*.c
    ${CMAKE_SOURCE_DIR}/src/launcher/*.cpp
)

# Themes sources
file(GLOB_RECURSE THEMES_SOURCES
    ${CMAKE_SOURCE_DIR}/src/themes/*.c
    ${CMAKE_SOURCE_DIR}/src/themes/*.cpp
)

# Settings sources
file(GLOB_RECURSE SETTINGS_SOURCES
    ${CMAKE_SOURCE_DIR}/src/settings/*.c
    ${CMAKE_SOURCE_DIR}/src/settings/*.cpp
)

# Storage sources
file(GLOB_RECURSE STORAGE_SOURCES
    ${CMAKE_SOURCE_DIR}/src/storage/*.c
    ${CMAKE_SOURCE_DIR}/src/storage/*.cpp
)

# Input sources
file(GLOB_RECURSE INPUT_SOURCES
    ${CMAKE_SOURCE_DIR}/src/input/*.c
    ${CMAKE_SOURCE_DIR}/src/input/*.cpp
)

# Search sources
file(GLOB_RECURSE SEARCH_SOURCES
    ${CMAKE_SOURCE_DIR}/src/search/*.c
    ${CMAKE_SOURCE_DIR}/src/search/*.cpp
)

# Compatibility sources
file(GLOB_RECURSE COMPATIBILITY_SOURCES
    ${CMAKE_SOURCE_DIR}/src/compatibility/*.c
    ${CMAKE_SOURCE_DIR}/src/compatibility/*.cpp
)

# Utils sources
file(GLOB_RECURSE UTILS_SOURCES
    ${CMAKE_SOURCE_DIR}/src/utils/*.c
    ${CMAKE_SOURCE_DIR}/src/utils/*.cpp
)

# Main entry point
set(MAIN_SOURCE ${CMAKE_SOURCE_DIR}/src/main.c)

# All sources
set(ALL_SOURCES
    ${MAIN_SOURCE}
    ${CORE_SOURCES}
    ${UI_SOURCES}
    ${LIBRARY_SOURCES}
    ${IDENTIFICATION_SOURCES}
    ${MANUAL_MANAGER_SOURCES}
    ${LAUNCHER_SOURCES}
    ${THEMES_SOURCES}
    ${SETTINGS_SOURCES}
    ${STORAGE_SOURCES}
    ${INPUT_SOURCES}
    ${SEARCH_SOURCES}
    ${COMPATIBILITY_SOURCES}
    ${UTILS_SOURCES}
)

# =============================================================================
# LIBRARIES
# =============================================================================

# Create static libraries for each module
add_library(razr_core STATIC ${CORE_SOURCES})
add_library(razr_ui STATIC ${UI_SOURCES})
add_library(razr_library STATIC ${LIBRARY_SOURCES})
add_library(razr_identification STATIC ${IDENTIFICATION_SOURCES})
add_library(razr_manual_manager STATIC ${MANUAL_MANAGER_SOURCES})
add_library(razr_launcher_lib STATIC ${LAUNCHER_SOURCES})
add_library(razr_themes STATIC ${THEMES_SOURCES})
add_library(razr_settings STATIC ${SETTINGS_SOURCES})
add_library(razr_storage STATIC ${STORAGE_SOURCES})
add_library(razr_input STATIC ${INPUT_SOURCES})
add_library(razr_search STATIC ${SEARCH_SOURCES})
add_library(razr_compatibility STATIC ${COMPATIBILITY_SOURCES})
add_library(razr_utils STATIC ${UTILS_SOURCES})

# Main executable
add_executable(razr_launcher ${MAIN_SOURCE})

# Link libraries
target_link_libraries(razr_launcher
    razr_core
    razr_ui
    razr_library
    razr_identification
    razr_manual_manager
    razr_launcher_lib
    razr_themes
    razr_settings
    razr_storage
    razr_input
    razr_search
    razr_compatibility
    razr_utils
)

if(PS4_TARGET)
    target_link_libraries(razr_launcher ${PS4_LIBS})
    
    # PS4-specific: create SELF and PKG
    add_custom_command(
        TARGET razr_launcher POST_BUILD
        COMMAND ${OPENORBIS_ROOT}/bin/create-fself
            $<TARGET_FILE:razr_launcher>
            $<TARGET_FILE_DIR:razr_launcher>/eboot.bin
        COMMENT "Creating PS4 SELF (eboot.bin)"
    )
    
    # PKG creation would be a separate step
    add_custom_target(create_pkg
        COMMAND ${CMAKE_COMMAND} -E echo "PKG creation requires orbis-pub-cmd and package configuration"
        COMMENT "PKG creation step (manual)"
        DEPENDS razr_launcher
    )
else()
    # Native libraries for testing
    find_library(PTHREAD pthread)
    find_library(DL dl)
    find_library(M m)
    find_library(CJSON cjson)
    target_link_libraries(razr_launcher ${PTHREAD} ${DL} ${M} ${CJSON})
endif()

# =============================================================================
# INSTALL
# =============================================================================

install(TARGETS razr_launcher
    RUNTIME DESTINATION bin
)

# =============================================================================
# TESTS
# =============================================================================

enable_testing()
file(GLOB TEST_SOURCES ${CMAKE_SOURCE_DIR}/tests/*.c ${CMAKE_SOURCE_DIR}/tests/*.cpp)
if(TEST_SOURCES)
    add_executable(razr_tests ${TEST_SOURCES})
    target_link_libraries(razr_tests
        razr_core
        razr_ui
        razr_library
        razr_identification
        razr_manual_manager
        razr_launcher
        razr_themes
        razr_settings
        razr_storage
        razr_input
        razr_search
        razr_compatibility
        razr_utils
    )
    if(NOT PS4_TARGET)
        target_link_libraries(razr_tests ${PTHREAD} ${DL} ${M})
    endif()
    add_test(NAME razr_unit_tests COMMAND razr_tests)
endif()

# =============================================================================
# CPACK FOR PACKAGING (native builds)
# =============================================================================

if(NOT PS4_TARGET)
    include(CPack)
    set(CPACK_PACKAGE_NAME "RAZR-Launcher")
    set(CPACK_PACKAGE_VERSION ${PROJECT_VERSION})
    set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "RAZR Launcher - PS4 Homebrew Launcher")
    set(CPACK_GENERATOR "TGZ")
endif()