cmake_minimum_required(VERSION 3.24)

project(GameOfLife LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

#option(ENABLE_CUDA "Build with CUDA support" OFF)
option(ENABLE_OPENMP "Enable OpenMP" ON)
option(ENABLE_MPI "Enable MPI" OFF)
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
)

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

if(ENABLE_MPI)
    # Try to help FindMPI on Windows/MSVC by pointing it to the MS-MPI SDK (headers + import lib)
    if(WIN32)
        set(_msmpi_roots
            "C:/Program Files (x86)/Microsoft SDKs/MPI"
            "C:/Program Files/Microsoft MPI"
        )

        set(_msmpi_inc "")
        set(_msmpi_lib "")

        foreach(_root IN LISTS _msmpi_roots)
            if(EXISTS "${_root}/Include/mpi.h" OR EXISTS "${_root}/Include/msmpi.h")
                set(_msmpi_inc "${_root}/Include")
            endif()

            if(CMAKE_SIZEOF_VOID_P EQUAL 8)
                set(_candidate_lib_dir "${_root}/Lib/x64")
            else()
                set(_candidate_lib_dir "${_root}/Lib/x86")
            endif()

            if(EXISTS "${_candidate_lib_dir}/msmpi.lib")
                find_library(_tmp_msmplib NAMES msmpi PATHS "${_candidate_lib_dir}" NO_DEFAULT_PATH)
                if(_tmp_msmplib)
                    set(_msmpi_lib "${_tmp_msmplib}")
                endif()
            endif()

            if(_msmpi_inc AND _msmpi_lib)
                break()
            endif()
        endforeach()

        if(_msmpi_inc AND _msmpi_lib)
            message(STATUS "MS-MPI SDK detected: include=${_msmpi_inc}, lib=${_msmpi_lib}")
            # Provide hints to FindMPI (set common cache variables it looks for)
            set(MPI_C_LIB_NAMES msmpi CACHE STRING "MPI C lib name")
            set(MPI_CXX_LIB_NAMES msmpi CACHE STRING "MPI CXX lib name")

            set(MPI_C_INCLUDE_PATH  "${_msmpi_inc}" CACHE PATH "MPI C include path")
            set(MPI_CXX_INCLUDE_PATH "${_msmpi_inc}" CACHE PATH "MPI CXX include path")
            set(MPI_INCLUDE_PATH    "${_msmpi_inc}" CACHE PATH "MPI include path")
            set(MPI_C_INCLUDE_DIR   "${_msmpi_inc}" CACHE PATH "MPI C include dir")
            set(MPI_CXX_INCLUDE_DIR "${_msmpi_inc}" CACHE PATH "MPI CXX include dir")
            set(MPI_INCLUDE_DIR     "${_msmpi_inc}" CACHE PATH "MPI include dir")

            set(MPI_C_LIBRARIES     "${_msmpi_lib}" CACHE FILEPATH "MPI C libraries")
            set(MPI_CXX_LIBRARIES   "${_msmpi_lib}" CACHE FILEPATH "MPI CXX libraries")
            set(MPI_LIBRARIES       "${_msmpi_lib}" CACHE FILEPATH "MPI libraries")
            set(MPI_LIBRARY         "${_msmpi_lib}" CACHE FILEPATH "MPI import library")
        else()
            message(STATUS "MS-MPI SDK not found in common locations; find_package(MPI) will try default search paths")
        endif()
    endif()

    # find_package(MPI REQUIRED)
    # target_link_libraries(GameOfLife PRIVATE MPI::MPI_CXX)
    target_compile_definitions(GameOfLife PRIVATE USE_MPI)
endif()

#if(ENABLE_CUDA)
#    enable_language(CUDA)
#    find_package(CUDAToolkit REQUIRED)
#    target_link_libraries(GameOfLife PRIVATE CUDA::cudart)
#    # Add CUDA sources with target_sources(GameOfLife PRIVATE your_kernel.cu) when you create them.
#endif()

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

