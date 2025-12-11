cmake_minimum_required(VERSION 3.24)
project(GameOfLife LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

#option(ENABLE_CUDA "Build with CUDA support" OFF)
option(ENABLE_OPENMP "Enable OpenMP" ON)
option(ENABLE_MPI "Enable MPI" ON)

# Leave empty to let CMake/toolkit decide; override with e.g. "75;86"
#set(CMAKE_CUDA_ARCHITECTURES "" CACHE STRING "CUDA architectures list")

set(NUOPENGL_VERSION 0.1.0.1)
set(NUOPENGL_ROOT   ${CMAKE_CURRENT_SOURCE_DIR}/packages/nupengl.core.${NUOPENGL_VERSION}/build/native)
set(NUOPENGL_REDIST ${CMAKE_CURRENT_SOURCE_DIR}/packages/nupengl.core.redist.${NUOPENGL_VERSION}/build/native)

if(CMAKE_SIZEOF_VOID_P EQUAL 8)
    set(NUOPENGL_ARCH x64)
else()
    set(NUOPENGL_ARCH Win32)
endif()

set(NUOPENGL_INCLUDE ${NUOPENGL_ROOT}/include)
set(NUOPENGL_LIBDIR  ${NUOPENGL_ROOT}/lib/${NUOPENGL_ARCH})
set(NUOPENGL_BINDIR  ${NUOPENGL_REDIST}/bin/${NUOPENGL_ARCH})

add_executable(GameOfLife
        main.cpp
        GameState.cpp
        Render.cpp
 "mpi_func.h")

target_include_directories(GameOfLife
        PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}
        ${NUOPENGL_INCLUDE}
)

if(ENABLE_OPENMP)
    # On AppleClang, FindOpenMP often fails; try libomp via Homebrew
    if(APPLE)
        # Prefer Homebrew libomp if available
        find_library(LIBOMP NAMES omp PATHS
                /opt/homebrew/opt/libomp/lib
                /usr/local/opt/libomp/lib
        )
        if(LIBOMP)
            target_compile_options(GameOfLife PRIVATE -Xpreprocessor -fopenmp)
            target_link_libraries(GameOfLife PRIVATE ${LIBOMP})
            target_compile_definitions(GameOfLife PRIVATE USE_OPENMP)
        else()
            message(WARNING "libomp (OpenMP runtime) not found; disabling OpenMP on Apple.")
        endif()
    else()
        find_package(OpenMP REQUIRED)
        target_link_libraries(GameOfLife PRIVATE OpenMP::OpenMP_CXX)
        target_compile_definitions(GameOfLife PRIVATE USE_OPENMP)
    endif()
endif()


#if(ENABLE_CUDA)
#    enable_language(CUDA)
#    find_package(CUDAToolkit REQUIRED)
#    target_link_libraries(GameOfLife PRIVATE CUDA::cudart)
#    # Add CUDA sources with target_sources(GameOfLife PRIVATE your_kernel.cu) when you create them.
#endif()

# MPI support
# MPI support (allows manual include/lib paths)
# Provide manual MPI paths via the cache variables:
#  -MPI_INCLUDE_DIR (directory containing mpi.h)
#  -MPI_LIBRARY     (full path to the MPI import/library file, e.g. msmpi.lib or libmpi.a)
# Manual MPI paths (leave empty to use find_package)
# Set these to the full, correct paths for your installation (adjust arch if needed).
set(MPI_INCLUDE_DIR "C:/Program Files (x86)/Microsoft SDKs/MPI/Include" CACHE PATH "Manual MPI include directory (contains mpi.h)")
set(MPI_LIBRARY "C:/Program Files (x86)/Microsoft SDKs/MPI/Lib/x64/msmpi.lib" CACHE FILEPATH "Manual MPI library file (full path, e.g. .../msmpi.lib)")

if(ENABLE_MPI)
    if (MPI_INCLUDE_DIR AND MPI_LIBRARY)
        message(STATUS "Using manual MPI paths: include='${MPI_INCLUDE_DIR}' lib='${MPI_LIBRARY}'")
        target_include_directories(GameOfLife PRIVATE "${MPI_INCLUDE_DIR}")
        target_link_libraries(GameOfLife PRIVATE "${MPI_LIBRARY}")
        target_compile_definitions(GameOfLife PRIVATE USE_MPI)
    else()
        # Optional: help FindMPI on Windows/MSVC by providing common MS‑MPI SDK default
        if(MSVC AND NOT DEFINED ENV{MPI_ROOT})
            set(ENV{MPI_ROOT} "C:/Program Files (x86)/Microsoft SDKs/MPI")
        endif()

        find_package(MPI REQUIRED)

        # Debug printout
        message(STATUS "MPI found: ${MPI_FOUND}")
        message(STATUS "MPI include dirs: ${MPI_C_INCLUDE_PATH} ${MPI_CXX_INCLUDE_DIRS}")
        message(STATUS "MPI libs: ${MPI_LIBRARIES} ${MPI_CXX_LIBRARIES}")

        # Preferred: imported target
        if (TARGET MPI::MPI_CXX)
            target_link_libraries(GameOfLife PRIVATE MPI::MPI_CXX)
            target_compile_definitions(GameOfLife PRIVATE USE_MPI)
        else()
            # Compatibility fallback
            if (DEFINED MPI_CXX_INCLUDE_DIRS AND MPI_CXX_INCLUDE_DIRS)
                target_include_directories(GameOfLife PRIVATE ${MPI_CXX_INCLUDE_DIRS})
            elseif(DEFINED MPI_C_INCLUDE_PATH AND MPI_C_INCLUDE_PATH)
                target_include_directories(GameOfLife PRIVATE ${MPI_C_INCLUDE_PATH})
            elseif(DEFINED ENV{MPI_ROOT})
                target_include_directories(GameOfLife PRIVATE "$ENV{MPI_ROOT}/Include")
            else()
                message(WARNING "MPI include directory not set; you may need to set MPI_ROOT or MPI_C_INCLUDE_PATH")
            endif()

            if (DEFINED MPI_CXX_LIBRARIES AND MPI_CXX_LIBRARIES)
                target_link_libraries(GameOfLife PRIVATE ${MPI_CXX_LIBRARIES})
            elseif (DEFINED MPI_LIBRARIES AND MPI_LIBRARIES)
                target_link_libraries(GameOfLife PRIVATE ${MPI_LIBRARIES})
            elseif(DEFINED ENV{MPI_ROOT})
                target_link_libraries(GameOfLife PRIVATE "$ENV{MPI_ROOT}/Lib/x64/msmpi.lib")
            else()
                message(WARNING "MPI libraries not set; you may need to set MPI_ROOT or MPI_LIBRARIES")
            endif()

            target_compile_definitions(GameOfLife PRIVATE USE_MPI)
        endif()
    endif()
endif()

if(MSVC)
    target_link_directories(GameOfLife PRIVATE ${NUOPENGL_LIBDIR})
    target_compile_definitions(GameOfLife PRIVATE _CONSOLE) 
    target_compile_options(GameOfLife PRIVATE /W3 /sdl /permissive-)
endif()

find_package(OpenGL REQUIRED)

if(WIN32)
    target_link_libraries(GameOfLife
            PRIVATE
            freeglut
            glew32
            glfw3dll
            OpenGL::GL
            OpenGL::GLU
            user32
            gdi32
            winmm
    )

    add_custom_command(TARGET GameOfLife POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:GameOfLife>"
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${NUOPENGL_BINDIR}/freeglut.dll"
            "${NUOPENGL_BINDIR}/glew32.dll"
            "${NUOPENGL_BINDIR}/glfw3.dll"
            "$<TARGET_FILE_DIR:GameOfLife>"
            COMMENT "Copying OpenGL runtime DLLs to the output directory"
    )
elseif(APPLE)
    # Link against Apple OpenGL + GLUT (system or Homebrew)
    target_compile_definitions(GameOfLife PRIVATE GL_SILENCE_DEPRECATION)
    find_package(GLUT)
    if(GLUT_FOUND)
        target_include_directories(GameOfLife PRIVATE ${GLUT_INCLUDE_DIR})
        target_link_libraries(GameOfLife PRIVATE OpenGL::GL ${GLUT_LIBRARIES})
    else()
        # Fallback: try Homebrew freeglut
        find_library(GLUT_LIB NAMES glut PATHS
                /opt/homebrew/lib
                /usr/local/lib
        )
        if(GLUT_LIB)
            target_link_libraries(GameOfLife PRIVATE OpenGL::GL ${GLUT_LIB})
        else()
            message(FATAL_ERROR "GLUT not found. Install with 'brew install freeglut' or enable GLFW path.")
        endif()
    endif()
else()
    # Generic UNIX: just link OpenGL; tweak as needed for your distro
    target_link_libraries(GameOfLife PRIVATE OpenGL::GL)
endif()
