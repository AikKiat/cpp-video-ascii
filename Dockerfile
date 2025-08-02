FROM mcr.microsoft.com/devcontainers/cpp:ubuntu

WORKDIR /app

RUN apt-get update && apt-get install -y \
    build-essential git cmake curl unzip pkg-config \
    libssl-dev libcurl4-openssl-dev \
    autoconf automake libtool m4 ninja-build \
    python3 python3-pip python3-setuptools ca-certificates \ 
    nasm \
    && rm -rf /var/lib/apt/lists/*



RUN git clone https://github.com/microsoft/vcpkg.git /app/vcpkg
RUN /app/vcpkg/bootstrap-vcpkg.sh


COPY . .

RUN /app/vcpkg/vcpkg install --x-manifest-root=/app --triplet x64-linux

RUN rm -rf build && \
    cmake -B build -S . -DCMAKE_TOOLCHAIN_FILE=/app/vcpkg/scripts/buildsystems/vcpkg.cmake && \
    cmake --build build

EXPOSE 18080
CMD ["./build/exe"]
