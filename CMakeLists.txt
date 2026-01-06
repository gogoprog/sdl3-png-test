cmake_minimum_required(VERSION 3.15)
project(sdl3-png CXX)

add_executable(${PROJECT_NAME} src/main.cpp)

target_link_libraries(${PROJECT_NAME} ${CMAKE_CURRENT_LIST_DIR}/deps/lib/libSDL3.a png16)
target_include_directories(${PROJECT_NAME} PRIVATE ${CMAKE_CURRENT_LIST_DIR}/deps/include)

