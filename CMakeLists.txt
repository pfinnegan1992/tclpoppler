cmake_minimum_required(VERSION 3.14)
project(tclpoppler VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ---------------------------------------------------------------------------
# Find Tcl (headers + stub library)
# ---------------------------------------------------------------------------
find_package(TCL 8.6 REQUIRED)

# FindTCL only sets TCL_INCLUDE_PATH and TCL_LIBRARY.
# We need the stub library; derive its path from TCL_LIBRARY.
if(NOT TCL_STUB_LIBRARY)
    get_filename_component(_tcl_lib_dir "${TCL_LIBRARY}" DIRECTORY)
    # Try common stub library names
    foreach(_stub
            "libtclstub8.6.a"
            "libtclstub86.a"
            "tclstub86.lib")
        if(EXISTS "${_tcl_lib_dir}/${_stub}")
            set(TCL_STUB_LIBRARY "${_tcl_lib_dir}/${_stub}")
            break()
        endif()
    endforeach()
    # ActiveTcl places stubs under lib/
    if(NOT TCL_STUB_LIBRARY)
        find_library(TCL_STUB_LIBRARY
            NAMES tclstub8.6 tclstub86
            HINTS "${_tcl_lib_dir}" "${TCL_INCLUDE_PATH}/../lib"
                  "/opt/ActiveTcl-8.6/lib")
    endif()
endif()

if(NOT TCL_STUB_LIBRARY)
    message(FATAL_ERROR
        "Tcl stub library not found.\n"
        "Set TCL_STUB_LIBRARY to the path of libtclstub8.6.a (or equivalent).\n"
        "Example: cmake -DTCL_STUB_LIBRARY=/usr/lib/libtclstub8.6.a ..")
endif()

message(STATUS "Tcl includes : ${TCL_INCLUDE_PATH}")
message(STATUS "Tcl stubs    : ${TCL_STUB_LIBRARY}")

# ---------------------------------------------------------------------------
# Find Poppler C++ API
# ---------------------------------------------------------------------------
find_package(PkgConfig REQUIRED)
pkg_check_modules(POPPLER REQUIRED poppler-cpp>=0.30)

message(STATUS "Poppler CFLAGS: ${POPPLER_CFLAGS}")
message(STATUS "Poppler LIBS  : ${POPPLER_LIBRARIES}")

# ---------------------------------------------------------------------------
# Shared library target
# ---------------------------------------------------------------------------
add_library(tclpoppler SHARED generic/tclpoppler.cpp)

target_compile_definitions(tclpoppler PRIVATE
    USE_TCL_STUBS          # use the stubs interface — safe across Tcl minor versions
)

target_include_directories(tclpoppler PRIVATE
    ${TCL_INCLUDE_PATH}
    ${POPPLER_INCLUDE_DIRS}
)

target_link_libraries(tclpoppler PRIVATE
    ${TCL_STUB_LIBRARY}
    ${POPPLER_LIBRARIES}
)

target_link_directories(tclpoppler PRIVATE
    ${POPPLER_LIBRARY_DIRS}
)

# Tcl expects the file to be named exactly "tclpoppler.so" (no "lib" prefix)
set_target_properties(tclpoppler PROPERTIES
    PREFIX   ""
    OUTPUT_NAME "tclpoppler"
)

# Strip debug symbols in Release builds
if(CMAKE_BUILD_TYPE STREQUAL "Release")
    target_compile_options(tclpoppler PRIVATE -O2)
endif()

# ---------------------------------------------------------------------------
# Generate pkgIndex.tcl
# ---------------------------------------------------------------------------
set(PACKAGE_VERSION "${PROJECT_VERSION}")
configure_file(pkgIndex.tcl.in
               "${CMAKE_CURRENT_BINARY_DIR}/pkgIndex.tcl" @ONLY)

# ---------------------------------------------------------------------------
# Install
# ---------------------------------------------------------------------------
include(GNUInstallDirs)

set(TCL_PKG_DIR "${CMAKE_INSTALL_LIBDIR}/tclpoppler${PROJECT_VERSION}"
    CACHE PATH "Tcl package installation directory")

install(TARGETS tclpoppler
    LIBRARY DESTINATION "${TCL_PKG_DIR}")

install(FILES "${CMAKE_CURRENT_BINARY_DIR}/pkgIndex.tcl"
    DESTINATION "${TCL_PKG_DIR}")

# ---------------------------------------------------------------------------
# Summary
# ---------------------------------------------------------------------------
message(STATUS "")
message(STATUS "tclpoppler ${PROJECT_VERSION} configured")
message(STATUS "  Build type : ${CMAKE_BUILD_TYPE}")
message(STATUS "  Install to : ${TCL_PKG_DIR}")
message(STATUS "")
message(STATUS "Build with:")
message(STATUS "  cmake --build build/")
message(STATUS "  cmake --install build/   (or: sudo cmake --install build/)")
