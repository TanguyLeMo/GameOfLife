cmake_minimum_required(VERSION 3.24)
project(GameOfLife LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(ENABLE_CUDA "Build with CUDA support" OFF)
option(ENABLE_OPENMP "Enable OpenMP" ON)
option(ENABLE_MPI "Enable MPI" ON)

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
        Include/app/main.cpp
        src/GameState.cpp
        src/Render.cpp
 "Include/GameOfLife/mpi_func.h")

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
        find_path(LIBOMP_INCLUDE NAMES omp.h PATHS
            /opt/homebrew/opt/libomp/include
            /usr/local/opt/libomp/include
        )
        if(LIBOMP AND LIBOMP_INCLUDE)
            target_compile_options(GameOfLife PRIVATE -Xpreprocessor -fopenmp -Wno-c++11-narrowing)
            target_include_directories(GameOfLife PRIVATE ${LIBOMP_INCLUDE})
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


if(ENABLE_CUDA)
    # check nvdia toolkit installed
    enable_language(CUDA)
    find_package(CUDAToolkit QUIET)

    if(NOT CUDAToolkit_FOUND)
        message(FATAL_ERROR
                "ENABLE_CUDA=ON but CUDAToolkit was not found.\n"
                "Fixes:\n"
                "  • Install the NVIDIA CUDA Toolkit (or the CUDA components of your NVIDIA driver)\n"
                "  • Ensure nvcc is on PATH, or set CUDAToolkit_ROOT to the toolkit directory\n"
                "  • On Windows, also verify you installed the VS integration that matches your MSVC\n"
        )
    endif()
    target_link_libraries(GameOfLife PRIVATE CUDA::cudart)
    target_compile_definitions(GameOfLife PRIVATE USE_CUDA)
endif()

if(ENABLE_MPI)
    if (WIN32)
        set(ENV{MSMPI_INC} "C:/Program Files (x86)/Microsoft SDKs/MPI/Include")
        set(ENV{MSMPI_LIB64} "C:/Program Files (x86)/Microsoft SDKs/MPI/Lib/x64")
        find_package(MPI REQUIRED)
        target_link_libraries(GameOfLife PRIVATE MPI::MPI_CXX)
    endif()
    if (UNIX)
        find_package(MPI REQUIRED)
        target_link_libraries(GameOfLife PRIVATE MPI::MPI_CXX)
        target_compile_definitions(GameOfLife PRIVATE MPI_CXX)
    endif()
endif()
if(MSVC)
    target_link_directories(GameOfLife PRIVATE ${NUOPENGL_LIBDIR})
    target_compile_definitions(GameOfLife PRIVATE _CONSOLE)
    target_compile_options(GameOfLife PRIVATE /W3 /sdl /permissive-)
endif()
find_package(OpenGL REQUIRED)
if(WIN32)
    target_link_directories(GameOfLife PRIVATE ${NUOPENGL_LIBDIR})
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
    # Generic UNIX (Linux): Link OpenGL and GLUT
    find_package(GLUT REQUIRED)
    target_include_directories(GameOfLife PRIVATE ${GLUT_INCLUDE_DIR})
    target_link_libraries(GameOfLife PRIVATE OpenGL::GL OpenGL::GLU GLUT::GLUT)
endif()
