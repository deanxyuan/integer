cmake_minimum_required(VERSION 3.10)
project(integer VERSION 0.1.0 LANGUAGES C CXX)

# --- Options ---
option(BUILD_TESTS "Build unit tests" OFF)
option(BUILD_EXAMPLES "Build example programs" OFF)

# --- Interface library target ---
add_library(fx INTERFACE)
add_library(fx::fx ALIAS fx)

target_include_directories(fx INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)

target_compile_features(fx INTERFACE c_std_99 cxx_std_11)

# --- Tests ---
if(BUILD_TESTS)
    enable_testing()
    add_subdirectory(test)
endif()

# --- Examples ---
if(BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()

# --- Install rules ---
include(GNUInstallDirs)

install(TARGETS fx
    EXPORT fx-targets
)

install(DIRECTORY include/fx
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)

install(EXPORT fx-targets
    FILE fx-targets.cmake
    NAMESPACE fx::
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/fx
)

include(CMakePackageConfigHelpers)

configure_package_config_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/cmake/fx-config.cmake.in
    ${CMAKE_CURRENT_BINARY_DIR}/fx-config.cmake
    INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/fx
)

write_basic_package_version_file(
    ${CMAKE_CURRENT_BINARY_DIR}/fx-config-version.cmake
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion
)

install(FILES
    ${CMAKE_CURRENT_BINARY_DIR}/fx-config.cmake
    ${CMAKE_CURRENT_BINARY_DIR}/fx-config-version.cmake
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/fx
)
