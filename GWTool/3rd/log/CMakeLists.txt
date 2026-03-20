cmake_minimum_required(VERSION 3.10)

project(log VERSION 1.0.0 LANGUAGES CXX)

# ---------------------------------------------------------------------------------------
# Set default build to release
# ---------------------------------------------------------------------------------------
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE "Release" CACHE STRING "Choose Release or Debug" FORCE)
else()
  add_compile_options(-fPIC -Wall -g)
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)


set(CMAKE_CXX_EXTENSIONS OFF)
if(CMAKE_SYSTEM_NAME MATCHES "CYGWIN" OR CMAKE_SYSTEM_NAME MATCHES "MSYS")
    set(CMAKE_CXX_EXTENSIONS ON)
endif()

# make sure __cplusplus is defined when using msvc and enable parallel build
if(MSVC)
    string(APPEND CMAKE_CXX_FLAGS " /Zc:__cplusplus /MP")
endif()


if (WIN32 AND NOT CYGWIN)
    set (DEF_INSTALL_CMAKE_DIR CMake)
else ()
    set (DEF_INSTALL_CMAKE_DIR lib/cmake/${PROJECT_NAME})
endif ()

set (INSTALL_CMAKE_DIR ${DEF_INSTALL_CMAKE_DIR} CACHE PATH "Installation directory for CMake files")

SET(INSTALL_LIB_DIR lib CACHE PATH "Installation directory for libraries")
SET(INSTALL_INCLUDE_DIR include CACHE PATH "Installation directory for header files")

include(GNUInstallDirs)
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/include)
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/3rd/include)

aux_source_directory(${CMAKE_CURRENT_SOURCE_DIR}/src SRC_FILES)

file(GLOB_RECURSE LOG_HEADER_FILES1 "${CMAKE_CURRENT_SOURCE_DIR}/3rd/include/*.h*" )
file(GLOB_RECURSE LOG_HEADER_FILES2 "${CMAKE_CURRENT_SOURCE_DIR}/include/*.h*" )
file(GLOB_RECURSE LOG_SOURCE_FILES "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp" )


add_library(${PROJECT_NAME}  SHARED ${LOG_HEADER_FILES1} ${LOG_HEADER_FILES2}  ${LOG_SOURCE_FILES})
target_link_libraries(${PROJECT_NAME}  PRIVATE pthread  )

# INSTALL 
install(DIRECTORY ${CMAKE_SOURCE_DIR}/3rd/include/spdlog DESTINATION  "${INSTALL_INCLUDE_DIR}/log")

foreach( file ${LOG_HEADER_FILES2})
  install(FILES ${file} DESTINATION  "${INSTALL_INCLUDE_DIR}/log")
endforeach()

# 导出的库名称
set(TARGETS ${PROJECT_NAME}Targets)

# add_executable(main  ${CMAKE_CURRENT_SOURCE_DIR}/example/main.cpp)

# target_link_libraries(main PRIVATE pthread rt log )

add_subdirectory(example)

# add_library(zllog_static STATIC ${SOURCES})
# target_compile_definitions(zllog 		PRIVATE LOG_DEFAULT_FILTER=${LOG_LEVEL})
# target_compile_definitions(zllog_static PRIVATE LOG_DEFAULT_FILTER=${LOG_LEVEL})
# set_target_properties(zllog PROPERTIES PUBLIC_HEADER "./include/zl_log.h" VERSION 1 SOVERSION 1)
# set_target_properties(zllog_static PROPERTIES OUTPUT_NAME "zllog")

install(
  TARGETS ${PROJECT_NAME}
	EXPORT ${TARGETS}
	LIBRARY DESTINATION ${INSTALL_LIB_DIR}   # 动态库安装路径
        )
#install(FILES ${CMAKE_CURRENT_SOURCE_DIR}/include/Log.h ${CMAKE_CURRENT_SOURCE_DIR}/include/Logger.h DESTINATION ${INSTALL_INCLUDE_DIR})


export (TARGETS ${PROJECT_NAME} FILE ${CMAKE_BINARY_DIR}/${TARGETS}.cmake)
export (PACKAGE ${PROJECT_NAME})

# 配置文件模板
configure_file(logConfig.cmake.in "${CMAKE_CURRENT_BINARY_DIR}/logConfig.cmake" @ONLY)

# 安装生成的配置文件
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/logConfig.cmake"
  DESTINATION "${INSTALL_CMAKE_DIR}"
)

install (
    EXPORT ${TARGETS}
    DESTINATION "${INSTALL_CMAKE_DIR}"
)

