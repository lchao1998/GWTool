cmake_minimum_required(VERSION 3.10)

project(main VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_INSTALL_RPATH "${LOG_INSTALL_DIR}")

# find log library
find_package(log COMPONENTS thread REQUIRED)
message(STATUS "log path ${LOG_INSTALL_DIR}")
include_directories(${LOG_INCLUDE_DIRS})
link_directories(${LOG_INSTALL_DIR}/lib)
# end

message(STATUS  "log include :${LOG_INCLUDE_DIRS}")

if(log_FOUND)
  message(STATUS "log library found !")
else()
  message(FATAL_ERROR "log library not found !")
endif()

add_executable(${PROJECT_NAME} ${CMAKE_CURRENT_SOURCE_DIR}/main.cpp)
set_target_properties(${PROJECT_NAME} PROPERTIES EXCLUDE_FROM_ALL TRUE)

# add log library
target_link_libraries(${PROJECT_NAME} PRIVATE log pthread)
# end
