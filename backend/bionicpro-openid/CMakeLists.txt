cmake_minimum_required(VERSION 3.23)
project(BionicproOpenid VERSION 0.0.1)
set(VENDOR "Arseny802")

option(BUILD_TESTS "Build test programs" ON)

find_package(spdlog REQUIRED)
find_package(nlohmann_json REQUIRED)
find_package(redis++ REQUIRED)
find_package(cpr REQUIRED)
find_package(fmt REQUIRED)
find_package(picosha2 REQUIRED)

add_library(${PROJECT_NAME}_OBJ OBJECT
  src/keycloak_config.cpp
  src/pkce/state_store.cpp
  src/pkce/token_service_pkce.cpp
  src/jwtoken.cpp
  src/token_service.cpp
  src/token_storage.cpp
  src/utils.cpp
)
target_link_libraries(${PROJECT_NAME}_OBJ PUBLIC
  nlohmann_json::nlohmann_json
  redis++::redis++_static
  spdlog::spdlog
  cpr::cpr
  fmt::fmt
  picosha2::picosha2
)
set_target_properties(${PROJECT_NAME}_OBJ PROPERTIES
  CXX_STANDARD 20
  CXX_STANDARD_REQUIRED ON
)
target_include_directories(${PROJECT_NAME}_OBJ
  PUBLIC
    "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>"
    "$<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}/include>"
    "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>"
  PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
)

add_library(${PROJECT_NAME} STATIC)
target_link_libraries(${PROJECT_NAME} PRIVATE 
  ${PROJECT_NAME}_OBJ
  -static-libgcc 
  -static-libstdc++
)
target_include_directories(${PROJECT_NAME}
  PUBLIC
    "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>"
    "$<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}/include>"
    "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>"
  PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
)


if(BUILD_TESTS)
  enable_testing()
  set(PROJECT_TESTS "${PROJECT_NAME}.Test")

  find_package(GTest REQUIRED)
  include_directories(${GTEST_INCLUDE_DIRS})

  add_executable(${PROJECT_TESTS}
    tests/jwtoken.cpp
    tests/keycloak_config.cpp
    tests/pkce/state_store.cpp
    tests/pkce/token_service_pkce.cpp
    tests/utils.cpp
  )
  target_link_libraries(${PROJECT_TESTS}
    ${PROJECT_NAME}_OBJ
    GTest::gtest_main
    GTest::gtest
    GTest::gmock
    pthread
  )

  add_test(NAME "${PROJECT_TESTS}" COMMAND ${PROJECT_TESTS})
endif(BUILD_TESTS)
