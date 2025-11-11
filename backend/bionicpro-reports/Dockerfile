# Dependency time ---------------------------------------
ARG BASE_DEPENDENCY_IMAGE=bionicpro-cpp-builder
FROM ${BASE_DEPENDENCY_IMAGE}:latest AS bionicpro_reports_cpp_builder
FROM bionicpro_reports_cpp_builder AS bionicpro_reports_dependecies

ARG build_dir=/bionicpro_reports/build

ADD ./conanfile.txt /bionicpro_reports/deps/conanfile.txt
COPY --from=bionicpro_reports_cpp_builder /deps/conanprofile.txt /bionicpro_reports/deps/conanprofile.txt

RUN /root/.local/bin/conan install \
  /bionicpro_reports/deps/conanfile.txt \
  --profile:all=/deps/conanprofile.txt \
  --output-folder=$build_dir/ --build=missing

# Compile time ---------------------------------------
FROM bionicpro_reports_dependecies AS build

ARG toolchaine=$build_dir/build/linux-x86_64-gcc-release/generators/conan_toolchain.cmake

COPY . /bionicpro_reports
WORKDIR $build_dir

COPY --from=bionicpro-openid /bionicpro_openid/libBionicproOpenid.a /usr/local/lib/
COPY --from=bionicpro-openid /bionicpro_openid/include /bionicpro_reports/include

RUN cmake .. --toolchain=$toolchaine \
  -DCMAKE_BUILD_TYPE=Release && \
  cmake --build . && \
  CTEST_OUTPUT_ON_FAILURE=TRUE cmake --build . --target test
RUN ls /bionicpro_reports/build/

# Run time ---------------------------------------
FROM debian:stable-slim

ARG PORT=8083
ARG KEYCLOAK_HOST=keycloak
ARG KEYCLOAK_PORT=8080
ARG REDIS_HOST=redis
ARG REDIS_PORT=6379
ARG CLIENT_ID=reports-api
ARG CLIENT_SECRET=oNwoLQdvJAvRcL89SydqCWCe5ry1jMgq
ARG REALM=reports-realm
ENV PORT=$PORT
ENV KEYCLOAK_HOST=$KEYCLOAK_HOST
ENV KEYCLOAK_PORT=$KEYCLOAK_PORT
ENV REDIS_HOST=$REDIS_HOST
ENV REDIS_PORT=$REDIS_PORT
ENV CLIENT_ID=$CLIENT_ID
ENV CLIENT_SECRET=$CLIENT_SECRET
ENV REALM=$REALM

RUN groupadd -r yarch09 && useradd -r -g yarch09 yarch09
USER yarch09

WORKDIR /bionicpro_reports
COPY --from=build /bionicpro_reports/build/BionicproReports .

EXPOSE $PORT
ENTRYPOINT sh -c './BionicproReports --port=$PORT \
  --keykloak-host="$KEYCLOAK_HOST" --keykloak-port=$KEYCLOAK_PORT \
  --redis-host="$REDIS_HOST" --redis-port=$REDIS_PORT \
  --client-id="$CLIENT_ID" --client-secret="$CLIENT_SECRET" --realm="$REALM"'
