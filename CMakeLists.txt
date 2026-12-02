cmake_minimum_required(VERSION 3.20)
project(calc_lite VERSION 0.1.0 LANGUAGES C)

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

option(CALC_SANITIZE "Build with AddressSanitizer and UBSan" OFF)
if(CALC_SANITIZE AND CMAKE_C_COMPILER_ID MATCHES "Clang|GNU")
    add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer)
    add_link_options(-fsanitize=address,undefined)
endif()

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE)
endif()

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_library(calc_core STATIC
    src/util/error.c
    src/util/str.c
    src/num/calcnum.c
    src/num/bigint.c
    src/num/rational.c
    src/calc/lexer.c
    src/calc/parser.c
    src/calc/ast.c
    src/calc/ops.c
    src/calc.c
)
target_include_directories(calc_core PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}/calc_lite>)

add_library(calc_cli STATIC src/cli.c)
target_link_libraries(calc_cli PUBLIC calc_core)

add_executable(calc src/main.c)
target_link_libraries(calc PRIVATE calc_cli)

if(NOT WIN32)
    target_link_libraries(calc_core PUBLIC m)
endif()

if(CMAKE_C_COMPILER_ID MATCHES "Clang|GNU")
    foreach(tgt calc_core calc_cli calc)
        target_compile_options(${tgt} PRIVATE -Wall -Wextra)
    endforeach()
endif()

option(CALC_DEBUG "Build with function tracing" OFF)
if(CALC_DEBUG)
    foreach(tgt calc_core calc_cli calc)
        target_compile_definitions(${tgt} PRIVATE DEBUG=1)
    endforeach()
endif()

# Single-file reference implementation, not built by default:
#   cmake --build build --target calc_single
add_executable(calc_single EXCLUDE_FROM_ALL calc_single.c)
if(CMAKE_C_COMPILER_ID MATCHES "Clang|GNU")
    target_compile_options(calc_single PRIVATE -Wall -Wextra)
endif()
if(NOT WIN32)
    target_link_libraries(calc_single PRIVATE m)
endif()

add_executable(calc_lite EXCLUDE_FROM_ALL calc_lite.c)
if(CMAKE_C_COMPILER_ID MATCHES "Clang|GNU")
    target_compile_options(calc_lite PRIVATE -Wall -Wextra)
endif()
if(NOT WIN32)
    target_link_libraries(calc_lite PRIVATE m)
endif()

# Tests: cmake --build build --target check  (or ctest --test-dir build)
enable_testing()

foreach(t test_bigint test_rational test_expr)
    add_executable(${t} tests/${t}.c)
    target_link_libraries(${t} PRIVATE calc_core)
    target_include_directories(${t} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/tests)
    if(CMAKE_C_COMPILER_ID MATCHES "Clang|GNU")
        target_compile_options(${t} PRIVATE -g -Wall -Wextra)
    endif()
    add_test(NAME ${t} COMMAND ${t})
endforeach()

add_executable(test_cli tests/test_cli.c)
target_link_libraries(test_cli PRIVATE calc_cli)
target_include_directories(test_cli PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/tests)
if(CMAKE_C_COMPILER_ID MATCHES "Clang|GNU")
    target_compile_options(test_cli PRIVATE -g -Wall -Wextra)
endif()
add_test(NAME test_cli COMMAND test_cli)

add_custom_target(check
    COMMAND ${CMAKE_CTEST_COMMAND} --output-on-failure
    DEPENDS test_bigint test_rational test_expr test_cli
    WORKING_DIRECTORY ${CMAKE_BINARY_DIR})

# Install: libcalc_core, the calc executable, public headers under
# include/calc_lite, and package metadata for pkg-config and find_package.
install(TARGETS calc_core
    EXPORT calc_liteTargets
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})

install(TARGETS calc
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})

install(FILES src/calc.h
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/calc_lite)
install(DIRECTORY src/calc src/num src/util
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/calc_lite
    FILES_MATCHING PATTERN "*.h")

install(EXPORT calc_liteTargets
    FILE calc_liteTargets.cmake
    NAMESPACE calc_lite::
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/calc_lite)

configure_package_config_file(
    cmake/calc_liteConfig.cmake.in
    ${CMAKE_CURRENT_BINARY_DIR}/calc_liteConfig.cmake
    INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/calc_lite)
write_basic_package_version_file(
    ${CMAKE_CURRENT_BINARY_DIR}/calc_liteConfigVersion.cmake
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion)
install(FILES
    ${CMAKE_CURRENT_BINARY_DIR}/calc_liteConfig.cmake
    ${CMAKE_CURRENT_BINARY_DIR}/calc_liteConfigVersion.cmake
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/calc_lite)

configure_file(cmake/calc_lite.pc.in ${CMAKE_CURRENT_BINARY_DIR}/calc_lite.pc @ONLY)
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/calc_lite.pc
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/pkgconfig)
