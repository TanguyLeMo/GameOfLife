# Use NVIDIA CUDA base image with Ubuntu 22.04
FROM nvidia/cuda:12.4.1-devel-ubuntu22.04

# Set environment variables
ENV DEBIAN_FRONTEND=noninteractive
ENV CUDA_HOME=/usr/local/cuda
ENV PATH=${CUDA_HOME}/bin:${PATH}
ENV LD_LIBRARY_PATH=${CUDA_HOME}/lib64:${LD_LIBRARY_PATH}

# Install dependencies (Ubuntu + CUDA) - matching cmake-build-linux-cuda.yml
RUN apt-get update && apt-get install -y \
    software-properties-common \
    && add-apt-repository ppa:ubuntu-toolchain-r/test \
    && apt-get update && apt-get install -y \
    build-essential \
    gcc-13 \
    g++-13 \
    ninja-build \
    libomp-dev \
    libopenmpi-dev \
    libgl1-mesa-dev \
    libglu1-mesa-dev \
    freeglut3-dev \
    libx11-dev \
    libxrandr-dev \
    libxinerama-dev \
    libxcursor-dev \
    python3 \
    python3-pip \
    && rm -rf /var/lib/apt/lists/*

# Set GCC 13 as default
RUN update-alternatives --install /usr/bin/gcc gcc /usr/bin/gcc-13 100 && \
    update-alternatives --install /usr/bin/g++ g++ /usr/bin/g++-13 100

# Install CMake 3.24+ via pip
RUN pip3 install cmake==3.28.3

# Create workspace directory
WORKDIR /workspace

# Copy project files
COPY . .

# Create build directory
RUN cmake -E make_directory /workspace/build

# Configure CMake (Linux - CUDA enabled) - matching cmake-build-linux-cuda.yml
WORKDIR /workspace/build
RUN cmake -S /workspace/GameOfLife -B /workspace/build -G "Unix Makefiles" \
    -DCMAKE_C_COMPILER=/usr/bin/gcc-13 \
    -DCMAKE_CXX_COMPILER=/usr/bin/g++-13 \
    -DCMAKE_BUILD_TYPE=Release \
    -DENABLE_OPENMP=ON \
    -DENABLE_MPI=ON \
    -DENABLE_CUDA=ON

# Build project
RUN cmake --build /workspace/build --config Release --verbose

# Verify executable was created (fail image build if missing)
RUN ls -la /workspace/build && test -x /workspace/build/GameOfLife

# Set the entry point
ENTRYPOINT ["/workspace/build/GameOfLife"]
