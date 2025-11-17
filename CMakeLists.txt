cmake_minimum_required(VERSION 3.10)
project(trc20tools)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find OpenCL (optional)
# Try to find OpenCL in common locations
find_package(OpenCL QUIET)

# If not found, try manual search for common Windows locations
if(NOT OpenCL_FOUND)
    # Try to find CUDA installation (NVIDIA GPUs)
    # Check standard location first
    file(GLOB CUDA_VERSIONS "$ENV{ProgramFiles}/NVIDIA Corporation/NVIDIA GPU Computing Toolkit/CUDA/*")
    
    # Check custom installation path (D:\NVIDlA GPU Computing)
    if(NOT CUDA_VERSIONS)
        # Check direct path: D:\NVIDlA GPU Computing\include\CL
        if(EXISTS "D:/NVIDlA GPU Computing/include/CL/cl.h")
            set(CUSTOM_CUDA_BASE "D:/NVIDlA GPU Computing")
            set(CUDA_INCLUDE "${CUSTOM_CUDA_BASE}/include")
            set(CUDA_LIB "${CUSTOM_CUDA_BASE}/lib/x64")
            # Try alternative lib paths
            if(NOT EXISTS "${CUDA_LIB}/OpenCL.lib")
                set(CUDA_LIB "${CUSTOM_CUDA_BASE}/lib")
            endif()
            if(NOT EXISTS "${CUDA_LIB}/OpenCL.lib")
                set(CUDA_LIB "${CUSTOM_CUDA_BASE}/lib/Win32")
            endif()
            
            set(OpenCL_INCLUDE_DIR "${CUDA_INCLUDE}")
            find_library(OpenCL_LIBRARY
                NAMES OpenCL
                PATHS "${CUDA_LIB}" "${CUSTOM_CUDA_BASE}/lib" "${CUSTOM_CUDA_BASE}/lib64" "C:/Windows/System32"
                DOC "OpenCL library"
            )
            if(OpenCL_LIBRARY)
                set(OpenCL_FOUND TRUE)
                set(OpenCL_INCLUDE_DIRS ${OpenCL_INCLUDE_DIR})
                set(OpenCL_LIBRARIES ${OpenCL_LIBRARY})
                message(STATUS "OpenCL found via custom path: ${OpenCL_LIBRARY}")
                message(STATUS "OpenCL include: ${OpenCL_INCLUDE_DIRS}")
            endif()
        endif()
        
        # Also check standard CUDA structure
        file(GLOB CUDA_VERSIONS "D:/NVIDlA GPU Computing/CUDA/*")
        file(GLOB CUDA_VERSIONS_ALT "D:/NVIDlA GPU Computing/*/CUDA/*")
        if(CUDA_VERSIONS_ALT)
            list(APPEND CUDA_VERSIONS ${CUDA_VERSIONS_ALT})
        endif()
        # Also check for direct version directories
        file(GLOB CUDA_DIRS "D:/NVIDlA GPU Computing/*")
        foreach(CUDA_DIR ${CUDA_DIRS})
            if(IS_DIRECTORY "${CUDA_DIR}" AND EXISTS "${CUDA_DIR}/include/CL/cl.h")
                list(APPEND CUDA_VERSIONS "${CUDA_DIR}")
            endif()
        endforeach()
    endif()
    
    if(CUDA_VERSIONS)
        list(SORT CUDA_VERSIONS)
        list(REVERSE CUDA_VERSIONS)
        list(GET CUDA_VERSIONS 0 LATEST_CUDA)
        set(CUDA_INCLUDE "${LATEST_CUDA}/include")
        set(CUDA_LIB "${LATEST_CUDA}/lib/x64")
        
        # Also try lib64 for some installations
        if(NOT EXISTS "${CUDA_LIB}/OpenCL.lib")
            set(CUDA_LIB "${LATEST_CUDA}/lib64")
        endif()
        
        if(EXISTS "${CUDA_INCLUDE}/CL/cl.h")
            set(OpenCL_INCLUDE_DIR "${CUDA_INCLUDE}")
            # Try multiple library paths
            find_library(OpenCL_LIBRARY
                NAMES OpenCL
                PATHS 
                    "${CUDA_LIB}" 
                    "${LATEST_CUDA}/lib/x64"
                    "${LATEST_CUDA}/lib64"
                    "${LATEST_CUDA}/lib"
                    "C:/Windows/System32"
                DOC "OpenCL library"
            )
            if(OpenCL_LIBRARY)
                set(OpenCL_FOUND TRUE)
                set(OpenCL_INCLUDE_DIRS ${OpenCL_INCLUDE_DIR})
                set(OpenCL_LIBRARIES ${OpenCL_LIBRARY})
                message(STATUS "OpenCL found via CUDA: ${OpenCL_LIBRARY}")
                message(STATUS "OpenCL include: ${OpenCL_INCLUDE_DIRS}")
            else()
                # If library not found, try system32 (OpenCL.dll)
                find_library(OpenCL_LIBRARY
                    NAMES OpenCL
                    PATHS "C:/Windows/System32"
                    DOC "OpenCL library (system)"
                )
                if(OpenCL_LIBRARY)
                    set(OpenCL_FOUND TRUE)
                    set(OpenCL_INCLUDE_DIRS ${OpenCL_INCLUDE_DIR})
                    set(OpenCL_LIBRARIES ${OpenCL_LIBRARY})
                    message(STATUS "OpenCL found: ${OpenCL_LIBRARY}")
                    message(STATUS "OpenCL include: ${OpenCL_INCLUDE_DIRS}")
                endif()
            endif()
        endif()
    endif()
    
    # If still not found, try system32 (OpenCL.dll is usually there)
    if(NOT OpenCL_FOUND)
        find_library(OpenCL_LIBRARY
            NAMES OpenCL
            PATHS "C:/Windows/System32"
            DOC "OpenCL library"
        )
        if(OpenCL_LIBRARY)
            # Try common include paths including custom CUDA path
            find_path(OpenCL_INCLUDE_DIR
                NAMES CL/cl.h OpenCL/cl.h
                PATHS
                    "D:/NVIDlA GPU Computing/include"
                    "D:/NVIDIA GPU Computing/include"
                    "D:/NVIDIA GPU Computing/*/include"
                    "D:/NVIDIA GPU Computing/CUDA/*/include"
                    "$ENV{ProgramFiles}/NVIDIA Corporation/NVIDIA GPU Computing Toolkit/CUDA/v*/include"
                    "$ENV{ProgramFiles(x86)}/AMD APP SDK/*/include"
                    "$ENV{ProgramFiles}/Intel/OpenCL SDK/*/include"
                    "$ENV{ProgramFiles(x86)}/Intel/OpenCL SDK/*/include"
                DOC "OpenCL include directory"
            )
            if(OpenCL_INCLUDE_DIR)
                set(OpenCL_FOUND TRUE)
                set(OpenCL_INCLUDE_DIRS ${OpenCL_INCLUDE_DIR})
                set(OpenCL_LIBRARIES ${OpenCL_LIBRARY})
                message(STATUS "OpenCL found in system: ${OpenCL_LIBRARY}")
                message(STATUS "OpenCL include: ${OpenCL_INCLUDE_DIRS}")
            endif()
        endif()
    endif()
endif()

# Include directories
if(OpenCL_FOUND)
    include_directories(${OpenCL_INCLUDE_DIRS})
    add_definitions(-DHAVE_OPENCL)
    message(STATUS "OpenCL enabled: ${OpenCL_LIBRARIES}")
else()
    message(WARNING "OpenCL not found. GPU acceleration will be disabled.")
    message(WARNING "To enable GPU acceleration:")
    message(WARNING "  1. Install NVIDIA CUDA Toolkit (includes OpenCL)")
    message(WARNING "  2. Or install Intel OpenCL SDK")
    message(WARNING "  3. Or install AMD APP SDK")
endif()
include_directories(src)

# Source files
set(SOURCES
    src/main.cpp
    src/Dispatcher.cpp
    src/Address.cpp
    src/Base58.cpp
    src/SHA256.cpp
    src/Keccak256.cpp
    src/Secp256k1.cpp
    src/FileLogger.cpp
    src/MatchRule.cpp
)

# Header files
set(HEADERS
    src/Dispatcher.hpp
    src/Address.hpp
    src/Base58.hpp
    src/SHA256.hpp
    src/Keccak256.hpp
    src/Secp256k1.hpp
    src/FileLogger.hpp
    src/MatchRule.hpp
)

# Create executable
add_executable(${PROJECT_NAME} ${SOURCES} ${HEADERS})

# Link OpenCL (if found)
if(OpenCL_FOUND)
    target_link_libraries(${PROJECT_NAME} ${OpenCL_LIBRARIES})
    message(STATUS "OpenCL found: ${OpenCL_LIBRARIES}")
else()
    message(WARNING "OpenCL not found. GPU acceleration will be disabled.")
endif()

# Find libsecp256k1 (try multiple methods)
set(SECP256K1_FOUND FALSE)

# Method 1: Try vcpkg (if installed)
# Set vcpkg root if not already set
if(NOT DEFINED VCPKG_ROOT AND EXISTS "${CMAKE_SOURCE_DIR}/vcpkg-master")
    set(VCPKG_ROOT "${CMAKE_SOURCE_DIR}/vcpkg-master")
    set(CMAKE_TOOLCHAIN_FILE "${VCPKG_ROOT}/scripts/buildsystems/vcpkg.cmake" CACHE STRING "")
    message(STATUS "Using vcpkg from: ${VCPKG_ROOT}")
endif()

# vcpkg provides unofficial-secp256k1 package
find_package(unofficial-secp256k1 CONFIG QUIET)
if(unofficial-secp256k1_FOUND)
    set(SECP256K1_FOUND TRUE)
    set(secp256k1_FOUND TRUE)  # Alias for compatibility
    message(STATUS "libsecp256k1 found via vcpkg (unofficial-secp256k1)")
endif()

# Also try standard name (for other package managers)
if(NOT SECP256K1_FOUND)
    find_package(secp256k1 CONFIG QUIET)
    if(secp256k1_FOUND)
        set(SECP256K1_FOUND TRUE)
        message(STATUS "libsecp256k1 found via vcpkg")
    endif()
endif()

# Method 2: Try pkg-config (Linux/Mac)
if(NOT SECP256K1_FOUND)
    find_package(PkgConfig QUIET)
    if(PkgConfig_FOUND)
        pkg_check_modules(SECP256K1 QUIET libsecp256k1)
        if(SECP256K1_FOUND)
            message(STATUS "libsecp256k1 found via pkg-config")
        endif()
    endif()
endif()

# Method 3: Try as submodule (third_party/secp256k1)
if(NOT SECP256K1_FOUND AND EXISTS "${CMAKE_SOURCE_DIR}/third_party/secp256k1/CMakeLists.txt")
    add_subdirectory(third_party/secp256k1)
    set(SECP256K1_FOUND TRUE)
    set(SECP256K1_INCLUDE_DIRS "${CMAKE_SOURCE_DIR}/third_party/secp256k1/include")
    set(SECP256K1_LIBRARIES secp256k1)
    message(STATUS "libsecp256k1 found as submodule")
endif()

# Method 4: Try manual search
if(NOT SECP256K1_FOUND)
    find_path(SECP256K1_INCLUDE_DIR
        NAMES secp256k1.h
        PATHS
            "${CMAKE_SOURCE_DIR}/third_party/secp256k1/include"
            "${CMAKE_SOURCE_DIR}/third_party/secp256k1"
            "${CMAKE_SOURCE_DIR}/vcpkg-master/installed/x64-windows/include"
            "${CMAKE_SOURCE_DIR}/vcpkg-master/installed/x86-windows/include"
            "/usr/local/include"
            "/usr/include"
            "$ENV{VCPKG_ROOT}/installed/x64-windows/include"
            "$ENV{VCPKG_ROOT}/installed/x86-windows/include"
    )
    
    find_library(SECP256K1_LIBRARY
        NAMES secp256k1 libsecp256k1
        PATHS
            "${CMAKE_SOURCE_DIR}/third_party/secp256k1/.libs"
            "${CMAKE_SOURCE_DIR}/third_party/secp256k1"
            "${CMAKE_SOURCE_DIR}/vcpkg-master/installed/x64-windows/lib"
            "${CMAKE_SOURCE_DIR}/vcpkg-master/installed/x86-windows/lib"
            "/usr/local/lib"
            "/usr/lib"
            "$ENV{VCPKG_ROOT}/installed/x64-windows/lib"
            "$ENV{VCPKG_ROOT}/installed/x86-windows/lib"
    )
    
    if(SECP256K1_INCLUDE_DIR AND SECP256K1_LIBRARY)
        set(SECP256K1_FOUND TRUE)
        set(SECP256K1_INCLUDE_DIRS ${SECP256K1_INCLUDE_DIR})
        
        # Check for precomputed library (required by vcpkg's secp256k1)
        find_library(SECP256K1_PRECOMPUTED_LIBRARY
            NAMES secp256k1_precomputed
            PATHS
                "${CMAKE_SOURCE_DIR}/vcpkg-master/installed/x64-windows/lib"
                "${CMAKE_SOURCE_DIR}/vcpkg-master/installed/x86-windows/lib"
                "$ENV{VCPKG_ROOT}/installed/x64-windows/lib"
                "$ENV{VCPKG_ROOT}/installed/x86-windows/lib"
        )
        
        if(SECP256K1_PRECOMPUTED_LIBRARY)
            set(SECP256K1_LIBRARIES ${SECP256K1_LIBRARY} ${SECP256K1_PRECOMPUTED_LIBRARY})
            message(STATUS "libsecp256k1 found manually: ${SECP256K1_LIBRARY}")
            message(STATUS "libsecp256k1_precomputed found: ${SECP256K1_PRECOMPUTED_LIBRARY}")
        else()
            set(SECP256K1_LIBRARIES ${SECP256K1_LIBRARY})
            message(STATUS "libsecp256k1 found manually: ${SECP256K1_LIBRARY}")
            message(WARNING "secp256k1_precomputed library not found - may cause linking errors")
        endif()
    endif()
endif()

# Link libsecp256k1 if found
if(SECP256K1_FOUND)
    if(unofficial-secp256k1_FOUND)
        # vcpkg provides unofficial-secp256k1 with these targets
        target_link_libraries(${PROJECT_NAME} 
            unofficial::secp256k1 
            unofficial::secp256k1_precomputed
        )
        message(STATUS "libsecp256k1 enabled via unofficial-secp256k1 - addresses will be chain-compatible!")
    elseif(secp256k1_FOUND)
        # Standard secp256k1 package
        target_link_libraries(${PROJECT_NAME} secp256k1::secp256k1)
        message(STATUS "libsecp256k1 enabled - addresses will be chain-compatible!")
    else()
        target_include_directories(${PROJECT_NAME} PRIVATE ${SECP256K1_INCLUDE_DIRS})
        target_link_libraries(${PROJECT_NAME} ${SECP256K1_LIBRARIES})
        message(STATUS "libsecp256k1 enabled - addresses will be chain-compatible!")
    endif()
    add_definitions(-DHAVE_LIBSECP256K1)
else()
    message(WARNING "libsecp256k1 not found - using fallback implementation")
    message(WARNING "Generated addresses may NOT work on TRON network!")
    message(WARNING "To enable libsecp256k1:")
    message(WARNING "  1. Install via vcpkg: vcpkg install secp256k1:x64-windows")
    message(WARNING "  2. Or add as submodule: git submodule add https://github.com/bitcoin-core/secp256k1.git third_party/secp256k1")
    # Windows: link bcrypt for fallback secp256k1 via CNG
    if (WIN32)
        target_link_libraries(${PROJECT_NAME} bcrypt)
    endif()
endif()

# Copy OpenCL kernel to build directory and Release directory
configure_file(${CMAKE_SOURCE_DIR}/kernel/vanity.cl ${CMAKE_BINARY_DIR}/vanity.cl COPYONLY)
# Also copy to Release directory for runtime access
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
    ${CMAKE_SOURCE_DIR}/kernel/vanity.cl
    $<TARGET_FILE_DIR:${PROJECT_NAME}>/vanity.cl
)


