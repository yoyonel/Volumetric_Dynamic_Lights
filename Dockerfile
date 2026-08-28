FROM debian:bookworm-slim

RUN apt-get update && apt-get install -y --no-install-recommends \
    build-essential \
    cmake \
    ninja-build \
    freeglut3-dev \
    libglew-dev \
    libglu1-mesa-dev \
    libgl1-mesa-dev \
    libgl1-mesa-dri \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /app
COPY . /app

RUN rm -rf build && mkdir -p build && cd build && \
    cmake -G Ninja -DCMAKE_BUILD_TYPE=Release .. && \
    ninja

ENV DISPLAY=:0
WORKDIR /app/build
CMD ["./Volumetric_Dynamic_Lights"]
