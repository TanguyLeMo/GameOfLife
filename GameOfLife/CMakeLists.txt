cmake_minimum_required(VERSION 3.24)

option(ENABLE_CUDA   "Build with CUDA support" ON)
option(ENABLE_OPENMP "Enable OpenMP" ON)
option(ENABLE_MPI    "Enable MPI" ON)

# this needs to be so early to ensure proper CUDA support
if(ENABLE_CUDA)
    set(CMAKE_CUDA_STANDARD 20)
    set(CMAKE_CUDA_STANDARD_REQUIRED ON)
    set(CMAKE_CUDA_ARCHITECTURES native)
    project(GameOfLife LANGUAGES CXX CUDA)
else()
    project(GameOfLife LANGUAGES CXX)
endif()

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(ENABLE_OPENMP "Enable OpenMP" ON)
option(ENABLE_MPI    "Enable MPI" ON)

option(TURN_OFF_BENCHMARK "Build benchmark mode (no rendering loop)" ON)
option(ENABLE_DEBUG "printing debug variables at runtime" ON)
option(ENABLE_LARGE_SPACE_SHIP "determined set how game of Life" OFF)

#--Cmake configuration options--
message(STATUS "GameOfLife config:")
message(STATUS "  ENABLE_CUDA            = ${ENABLE_CUDA}")
message(STATUS "  ENABLE_OPENMP          = ${ENABLE_OPENMP}")
message(STATUS "  ENABLE_MPI             = ${ENABLE_MPI}")
message(STATUS "  ENABLE_DEBUG           = ${ENABLE_DEBUG}")
message(STATUS "  ENABLE_LARGE_SPACE_SHIP= ${ENABLE_LARGE_SPACE_SHIP}")
message(STATUS "  ENABLE_BENCHMARK       = ${TURN_OFF_BENCHMARK}")




add_executable(GameOfLife
        Include/app/main.cpp
        src/GameState.cpp
        src/GpuHandler.cu
        src/Render.cpp
        Include/GameOfLife/mpi_func.h
        Include/GameOfLife/cuda_func.h
        Include/GameOfLife/GpuHandler.h
)

target_compile_definitions(GameOfLife PRIVATE
        $<$<BOOL:${ENABLE_DEBUG}>:DEBUG>
        $<$<BOOL:${ENABLE_LARGE_SPACE_SHIP}>:LARGE_SPACE_SHIP>
        $<$<BOOL:${ENABLE_CUDA}>:USE_CUDA>
        $<$<BOOL:${ENABLE_OPENMP}>:USE_OPENMP>
        $<$<BOOL:${ENABLE_MPI}>:USE_MPI>
        $<$<BOOL:${TURN_OFF_BENCHMARK}>:NO_BENCHMARK>
)

target_include_directories(GameOfLife
        PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}
)

if(MSVC)
    target_compile_definitions(GameOfLife PRIVATE _CONSOLE)
    # MSVC flags for C++ only (not CUDA)
    target_compile_options(GameOfLife PRIVATE $<$<COMPILE_LANGUAGE:CXX>:/W3> $<$<COMPILE_LANGUAGE:CXX>:/sdl> $<$<COMPILE_LANGUAGE:CXX>:/permissive->)
endif()

# ---------------- Windows OpenGL third party package (NuGet style) ----------------
if(WIN32)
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

    target_include_directories(GameOfLife PRIVATE ${NUOPENGL_INCLUDE})
    target_link_directories(GameOfLife PRIVATE ${NUOPENGL_LIBDIR})
endif()

if(ENABLE_OPENMP)
    if(APPLE)
        find_package(OpenMP QUIET)
        find_library(LIBOMP NAMES omp PATHS
                /opt/homebrew/opt/libomp/lib
                /usr/local/opt/libomp/lib
        )
        find_path(LIBOMP_INCLUDE NAMES omp.h PATHS
                /opt/homebrew/opt/libomp/include
                /usr/local/opt/libomp/include
        )
        target_compile_options(GameOfLife PRIVATE -Xpreprocessor -fopenmp -Wno-c++11-narrowing)
        target_include_directories(GameOfLife PRIVATE ${LIBOMP_INCLUDE})
        target_link_libraries(GameOfLife PRIVATE ${LIBOMP})
    else()
        find_package(OpenMP REQUIRED COMPONENTS CXX)
        target_link_libraries(GameOfLife PRIVATE OpenMP::OpenMP_CXX)
    endif()
endif()

# ---------------- Optional feature: CUDA ----------------
if(ENABLE_CUDA)
    find_package(CUDAToolkit QUIET)
    if(NOT CUDAToolkit_FOUND)
        message(FATAL_ERROR
                "ENABLE_CUDA=ON but CUDAToolkit was not found.\n"
                "Fixes:\n"
                "  Install the NVIDIA CUDA Toolkit\n"
                "  Ensure nvcc is on PATH, or set CUDAToolkit_ROOT\n"
                "  On Windows, verify VS integration matches your MSVC\n"
        )
    endif()
    target_link_libraries(GameOfLife PRIVATE CUDA::cudart)
endif()

# ---------------- Optional feature: MPI ----------------
if(ENABLE_MPI)
    if(WIN32)
        # known problem for mpi not being found on windows systems. Workaround: set paths statically
        set(MSMPI_INC  "C:/Program Files (x86)/Microsoft SDKs/MPI/Include" CACHE PATH "MS-MPI include directory")
        set(MSMPI_LIB64 "C:/Program Files (x86)/Microsoft SDKs/MPI/Lib/x64" CACHE PATH "MS-MPI x64 lib directory")
        if(EXISTS "${MSMPI_INC}")
            set(ENV{MSMPI_INC} "${MSMPI_INC}")
        endif()
        if(EXISTS "${MSMPI_LIB64}")
            set(ENV{MSMPI_LIB64} "${MSMPI_LIB64}")
        endif()
        find_package(MPI REQUIRED)
        target_link_libraries(GameOfLife PRIVATE MPI::MPI_CXX)
    elseif(UNIX)
        find_package(MPI REQUIRED)
        target_link_libraries(GameOfLife PRIVATE MPI::MPI_CXX)
    endif()
endif()

# ---------------- OpenGL and windowing libraries ----------------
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
    target_compile_definitions(GameOfLife PRIVATE GL_SILENCE_DEPRECATION)

    # Prefer Homebrew freeglut so <GL/glut.h> works
    find_path(FREEGLUT_INCLUDE_DIR
            NAMES GL/glut.h
            PATHS /opt/homebrew/include /usr/local/include
            NO_DEFAULT_PATH
    )
    find_library(FREEGLUT_LIBRARY
            NAMES freeglut glut
            PATHS /opt/homebrew/lib /usr/local/lib
            NO_DEFAULT_PATH
    )
    target_include_directories(GameOfLife PRIVATE ${FREEGLUT_INCLUDE_DIR})
    target_link_libraries(GameOfLife PRIVATE OpenGL::GL ${FREEGLUT_LIBRARY})

else()
    find_package(GLUT REQUIRED)
    target_include_directories(GameOfLife PRIVATE ${GLUT_INCLUDE_DIR})
    target_link_libraries(GameOfLife PRIVATE OpenGL::GL OpenGL::GLU GLUT::GLUT)
endif()