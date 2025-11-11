cmake_minimum_required(VERSION 3.23)
project(BionicproBackend)
set(VENDOR "Arseny802")

option(BUILD_TESTS "Build test programs" ON)

add_subdirectory(bionicpro-openid)
add_subdirectory(bionicpro-auth)
add_subdirectory(bionicpro-reports)
