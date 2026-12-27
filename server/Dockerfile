FROM ubuntu:24.04

RUN apt-get update \
    && apt-get install -y --no-install-recommends \
        cmake \
        cppcheck \
        g++ \
        make \
        nlohmann-json3-dev \
        valgrind \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /build

CMD ["sh", "-c", "cmake -S /server -B /build && cmake --build /build -j && exec /build/radio-server 5000"]
