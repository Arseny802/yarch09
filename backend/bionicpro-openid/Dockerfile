# Dependency time ---------------------------------------
ARG BASE_DEPENDENCY_IMAGE=bionicpro-cpp-builder
FROM ${BASE_DEPENDENCY_IMAGE}:latest AS bionicpro_openid_cpp_builder
FROM bionicpro_openid_cpp_builder AS bionicpro_openid_dependecies

ARG build_dir=/bionicpro_openid/build

ADD ./conanfile.txt /bionicpro_openid/deps/conanfile.txt
COPY --from=bionicpro_openid_cpp_builder /deps/conanprofile.txt /bionicpro_openid/deps/conanprofile.txt

RUN /root/.local/bin/conan install \
  /bionicpro_openid/deps/conanfile.txt \
  --profile:all=/deps/conanprofile.txt \
  --output-folder=$build_dir/ --build=missing

# Compile time ---------------------------------------
FROM bionicpro_openid_dependecies AS build

ARG toolchaine=$build_dir/build/linux-x86_64-gcc-release/generators/conan_toolchain.cmake

COPY . /bionicpro_openid
WORKDIR $build_dir

RUN cmake .. --toolchain=$toolchaine \
  -DCMAKE_BUILD_TYPE=Release && \
  cmake --build . && \
  CTEST_OUTPUT_ON_FAILURE=TRUE cmake --build . --target test

# Run time ---------------------------------------
FROM debian:stable-slim AS bionicpro-openid

RUN groupadd -r yarch09 && useradd -r -g yarch09 yarch09
USER yarch09

WORKDIR /bionicpro_openid
COPY --from=build /bionicpro_openid/include ./include
COPY --from=build /bionicpro_openid/build/libBionicproOpenid.a .
RUN ls .
