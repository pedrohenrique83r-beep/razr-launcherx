cmake_minimum_required(VERSION 3.16)

option(PS4_TARGET "Build for PlayStation 4 using OpenOrbis" OFF)
set(OO_PS4_TOOLCHAIN "$ENV{OO_PS4_TOOLCHAIN}" CACHE PATH "OpenOrbis PS4 toolchain root")

# Cross-compilation settings must be applied before project() enables languages.
if(PS4_TARGET)
    if(NOT OO_PS4_TOOLCHAIN OR NOT EXISTS "${OO_PS4_TOOLCHAIN}/link.x")
        message(FATAL_ERROR "PS4_TARGET is ON, but OO_PS4_TOOLCHAIN does not point to an OpenOrbis SDK root containing link.x")
    endif()

    set(CMAKE_SYSTEM_NAME Generic)
    set(CMAKE_SYSTEM_PROCESSOR x86_64)
    set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)
    set(CMAKE_C_COMPILER clang CACHE FILEPATH "Clang C compiler" FORCE)
    set(CMAKE_CXX_COMPILER clang++ CACHE FILEPATH "Clang C++ compiler" FORCE)
    set(CMAKE_C_COMPILER_TARGET x86_64-pc-freebsd12-elf)
    set(CMAKE_CXX_COMPILER_TARGET x86_64-pc-freebsd12-elf)
    set(CMAKE_C_FLAGS_INIT "-fPIC -funwind-tables -isysroot ${OO_PS4_TOOLCHAIN} -isystem ${OO_PS4_TOOLCHAIN}/include")
    set(CMAKE_CXX_FLAGS_INIT "-fPIC -funwind-tables -isysroot ${OO_PS4_TOOLCHAIN} -isystem ${OO_PS4_TOOLCHAIN}/include -isystem ${OO_PS4_TOOLCHAIN}/include/c++/v1")
    set(CMAKE_EXE_LINKER_FLAGS_INIT "-fuse-ld=lld -nostdlib -Wl,-m,elf_x86_64 -Wl,-pie -Wl,--script=${OO_PS4_TOOLCHAIN}/link.x -Wl,--eh-frame-hdr -L${OO_PS4_TOOLCHAIN}/lib")
endif()

project(RAZR_Launcher VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib")
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib")

file(GLOB_RECURSE RAZR_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_SOURCE_DIR}/src/*.c"
    "${CMAKE_SOURCE_DIR}/src/*.cpp"
)
if(NOT RAZR_SOURCES)
    message(FATAL_ERROR "No C/C++ source files were found under src/")
endif()
if(NOT EXISTS "${CMAKE_SOURCE_DIR}/src/main.c")
    message(FATAL_ERROR "Expected entry point src/main.c was not found")
endif()

add_executable(razr_launcher ${RAZR_SOURCES})

file(GLOB_RECURSE RAZR_INCLUDE_CANDIDATES LIST_DIRECTORIES true "${CMAKE_SOURCE_DIR}/src/*")
set(RAZR_INCLUDE_DIRS "${CMAKE_SOURCE_DIR}/src")
foreach(_dir IN LISTS RAZR_INCLUDE_CANDIDATES)
    if(IS_DIRECTORY "${_dir}")
        list(APPEND RAZR_INCLUDE_DIRS "${_dir}")
    endif()
endforeach()
list(REMOVE_DUPLICATES RAZR_INCLUDE_DIRS)
target_include_directories(razr_launcher PRIVATE ${RAZR_INCLUDE_DIRS})

if(PS4_TARGET)
    message(STATUS "Configuring RAZR Launcher for PS4 with OpenOrbis: ${OO_PS4_TOOLCHAIN}")
    target_compile_options(razr_launcher PRIVATE -fno-strict-aliasing -ffunction-sections -fdata-sections)
    target_link_options(razr_launcher PRIVATE -Wl,--gc-sections)

    set(PS4_STUB_LIBRARIES
        SceLibKernel_stub SceLibc_stub SceLibm_stub ScePthread_stub
        SceGnm_stub SceGnmDriver_stub SceVideoOut_stub SceAudioOut_stub
        ScePad_stub SceKeyboard_stub SceMouse_stub SceIme_stub
        SceCommonDialog_stub SceSystemService_stub SceUserService_stub
        SceSaveData_stub SceNotification_stub SceShare_stub SceWebBrowser_stub
        SceHttp_stub SceSsl_stub SceNet_stub SceNetCtl_stub SceUdcd_stub
        SceUsb_stub SceHid_stub ScePower_stub SceRtc_stub SceCdlg_stub
        SceAppUtil_stub
    )
    target_link_libraries(razr_launcher PRIVATE
        ${PS4_STUB_LIBRARIES}
        c++ c++abi c m
        "${OO_PS4_TOOLCHAIN}/lib/crt1.o"
    )
else()
    message(STATUS "Configuring native host build (not a PS4 executable)")
    find_package(Threads REQUIRED)
    target_compile_options(razr_launcher PRIVATE -Wall -Wextra -Wpedantic)
    target_link_libraries(razr_launcher PRIVATE Threads::Threads ${CMAKE_DL_LIBS} m)
    find_library(CJSON_LIBRARY cjson)
    if(CJSON_LIBRARY)
        target_link_libraries(razr_launcher PRIVATE "${CJSON_LIBRARY}")
    endif()
endif()

include(CTest)
