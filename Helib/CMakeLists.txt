cmake_minimum_required(VERSION 3.10)
project(helib_project)

set(CMAKE_CXX_STANDARD 17)

find_package(OpenMP REQUIRED)

# set(NODE_ID "c02")
execute_process(COMMAND hostname OUTPUT_VARIABLE NODE_HOSTNAME)
string(STRIP "${NODE_HOSTNAME}" NODE_ID)

# Path configuration
set(HELIB_DIR "$ENV{HOME}/.local/HELIB/${NODE_ID}")
set(HELIB_INCLUDE_DIR "${HELIB_DIR}/include")
set(HELIB_LIB_DIR "${HELIB_DIR}/lib")
set(NTL_INCLUDE_DIR "${HELIB_DIR}/include")
set(NTL_LIB_DIR "${HELIB_DIR}/lib")
set(HEXL_INCLUDE_DIR "${HELIB_DIR}/include")
set(HEXL_LIB_DIR "${HELIB_DIR}/lib")
set(GMP_INCLUDE_DIR "${HELIB_DIR}/include")
set(GMP_LIB_DIR "${HELIB_DIR}/lib")

# Include directories
include_directories(
    ${HELIB_INCLUDE_DIR}
    ${NTL_INCLUDE_DIR}
    ${GMP_INCLUDE_DIR}
)

# Check if Hexl is installed
if(EXISTS "${HEXL_LIB_DIR}/libhexl.a" OR EXISTS "${HEXL_LIB_DIR}/libhexl.so")
    message(STATUS "Hexl detected in ${HEXL_LIB_DIR}")
    set(USE_HEXL TRUE)
    include_directories(${HEXL_INCLUDE_DIR})
else()
    message(STATUS "Hexl NOT detected, HElib will be compiled without Hexl")
    set(USE_HEXL FALSE)
endif()

# Variable for the source file
set(SOURCE_FILE "" CACHE STRING "Source file to compile")
message(STATUS "Compiling with source file: ${SOURCE_FILE}")

# Create executable
add_executable(helib_project ${SOURCE_FILE})

# Definitions
if(USE_HEXL)
    target_compile_definitions(helib_project PRIVATE 
        HELIB_HEXL
        USE_INTEL_HEXL
        ENABLE_HEXL_IN_HELIB
    )
endif()

# Configure linking flags
target_link_directories(helib_project PRIVATE
    ${HELIB_LIB_DIR}
    ${NTL_LIB_DIR}
    ${GMP_LIB_DIR}
    $<$<BOOL:${USE_HEXL}>:${HEXL_LIB_DIR}>  # Only if Hexl is present
)

# Link libraries
set(LIBS helib ntl gmp cpu_features pthread dl OpenMP::OpenMP_CXX)
if(USE_HEXL)
    list(APPEND LIBS hexl)
endif()

target_link_libraries(helib_project PRIVATE ${LIBS})

# Verify that libraries exist
foreach(LIB helib ntl gmp)
    if(NOT EXISTS "${HELIB_LIB_DIR}/lib${LIB}.a" AND 
       NOT EXISTS "${HELIB_LIB_DIR}/lib${LIB}.so")
        message(WARNING "Library ${LIB} not found in ${HELIB_LIB_DIR}")
    else()
        message(STATUS "Library ${LIB} found")
    endif()
endforeach()

if(USE_HEXL)
    if(NOT EXISTS "${HEXL_LIB_DIR}/libhexl.a" AND 
       NOT EXISTS "${HEXL_LIB_DIR}/libhexl.so")
        message(WARNING "Hexl declared as used, but not found in ${HEXL_LIB_DIR}")
    endif()
endif()