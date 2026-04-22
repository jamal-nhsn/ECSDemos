cmake_minimum_required (VERSION 3.13)

project("ECSDemos")

set(CMAKE_CXX_STANDARD           20)
set(CMAKE_CXX_STANDARD_REQUIRED YES)
set(CMAKE_CXX_EXTENSIONS        OFF)

add_subdirectory(vendor/raylib)
add_subdirectory(vendor/entt)
add_subdirectory(vendor/OvenECS)

add_executable(NoECSDemo   "NoECSDemo.cpp")
add_executable(EnTTDemo    "EnTTDemo.cpp")
add_executable(OvenECSDemo "OvenECSDemo.cpp")

target_link_libraries(NoECSDemo raylib_static)
target_link_libraries(
	EnTTDemo 
	raylib_static
	EnTT::EnTT
)
target_link_libraries(
	OvenECSDemo 
	raylib_static
	OvenECS
)