cmake_minimum_required(VERSION 3.21.1)

option(LINK_INSIGHT "Link Qt Insight Tracker library" ON)
option(BUILD_QDS_COMPONENTS "Build design studio components" ON)
configure_file(${CMAKE_CURRENT_SOURCE_DIR}/logConfig.ini ${CMAKE_BINARY_DIR}/logConfig.ini)

set(CurVersion 1.2.44)
project(GWToolApp LANGUAGES CXX VERSION ${CurVersion})

string(TIMESTAMP COMPILE_TIME %Y-%m-%d)
set(build_time ${COMPILE_TIME})
message(STATUS "--------------${build_time}")

if(CMAKE_SYSTEM_NAME MATCHES "Windows")
    message(STATUS "${CurVersion}_windows")
    set(MY_VERSIONINFO_RC "${CMAKE_CURRENT_SOURCE_DIR}/VersionInfo.rc")
    configure_file("${CMAKE_CURRENT_SOURCE_DIR}/VersionInfo.rc.in" "${MY_VERSIONINFO_RC}")
else()
    message(STATUS "${CurVersion}_windows")
endif()

set(CMAKE_AUTOMOC ON)

# add log by source.
include_directories(./3rd/log/3rd/include)
include_directories(./3rd/log/include)
set(LOG_SRC ./3rd/log/src/Logger.cpp)

# add crc library
include_directories(./3rd/crc)
file(GLOB  CRC_SRC "${CMAKE_CURRENT_SOURCE_DIR}/3rd/crc/*.cpp")

# add qxlsx
# QXlsx is under MIT license.
add_subdirectory(./3rd/QXlsx/QXlsx)

find_package(Qt6 6.2 REQUIRED COMPONENTS Core Gui Qml Quick SerialPort)
if (Qt6_VERSION VERSION_GREATER_EQUAL 6.3)
    qt_standard_project_setup()
endif()

qt_add_executable(${PROJECT_NAME}
    src/main.cpp
    src/AppController.h src/AppController.cpp
    src/CycleBuffer.h src/CycleBuffer.cpp
    src/CommonDefine.h
    ${LOG_SRC}
    ${CRC_SRC}
    src/LogModel.h src/LogModel.cpp
    src/ExportWorker.h src/ExportWorker.cpp
    logo.rc
    ${MY_VERSIONINFO_RC}
    src/AutoTestService.h src/AutoTestService.cpp
    src/ScannerSerialReader.h src/ScannerSerialReader.cpp
    src/SettingsWrapper.h src/SettingsWrapper.cpp
)

qt_add_resources(${PROJECT_NAME} "configuration"
    PREFIX "/"
    FILES
    qtquickcontrols2.conf
)

set_target_properties(${PROJECT_NAME} PROPERTIES
    WIN32_EXECUTABLE ON
)

target_link_libraries(${PROJECT_NAME} PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Qml
    Qt6::Quick
    QXlsx::QXlsx
    Qt6::SerialPort
)

if (WIN32)
    find_program(WINDEPLOY
        windeployqt
        REQUIRED
    )
    set(RIPOSITORY ${CMAKE_BINARY_DIR}/"$<IF:$<CONFIG:Debug>,Debug,Release>")
    set(DEPLOY_DIR ${RIPOSITORY}/${CMAKE_PROJECT_NAME})
    set(CONFIG_DIR ${DEPLOY_DIR}/config)
    set(PACKAGES_DIR ${DEPLOY_DIR}/packages)
    set(APP_COMPONENT_NAME com.zlingsmart.gw)
    set(APP_DATA_DIR ${PACKAGES_DIR}/${APP_COMPONENT_NAME}/data)
    set(APP_META_DIR ${PACKAGES_DIR}/${APP_COMPONENT_NAME}/meta)
    include(CPack)
    if(CMAKE_BUILD_TYPE STREQUAL "Debug")
        add_custom_target(deployapp
            COMMAND ${CMAKE_COMMAND} -E make_directory
                ${RIPOSITORY} ${DEPLOY_DIR} ${CONFIG_DIR} ${PACKAGES_DIR}
                ${APP_DATA_DIR} ${APP_META_DIR}
                ${APP_DATA_3RD_DIR}
            COMMAND ${CMAKE_COMMAND} -E copy
                ${CMAKE_BINARY_DIR}/${CMAKE_PROJECT_NAME}.exe
                ${APP_DATA_DIR}
            COMMAND ${CMAKE_COMMAND} -E copy
                ${CMAKE_SOURCE_DIR}/content/images/logo.ico
                ${APP_DATA_DIR}
            COMMAND ${CMAKE_COMMAND} -E copy
                ${CMAKE_BINARY_DIR}/3rd/QXlsx/QXlsx/QXlsxQt6.dll
                ${APP_DATA_DIR}
            COMMAND ${CMAKE_COMMAND} -E copy
                ${CMAKE_SOURCE_DIR}/shortcut.ini
                ${APP_DATA_DIR}
            COMMAND ${CMAKE_COMMAND} -E copy
                ${CMAKE_SOURCE_DIR}/logConfig.ini
                ${APP_DATA_DIR}
            COMMAND ${CMAKE_COMMAND} -E copy
                ${CMAKE_SOURCE_DIR}/shortcutscript.qs
                ${APP_META_DIR}
            COMMAND ${CMAKE_COMMAND} -E copy
                ${CMAKE_SOURCE_DIR}/config.xml
                ${CONFIG_DIR}
            COMMAND ${CMAKE_COMMAND} -E copy
                ${CMAKE_SOURCE_DIR}/package.xml
                ${APP_META_DIR}
            COMMAND ${WINDEPLOY}
                --qmldir ${CMAKE_SOURCE_DIR}/content
                ${APP_DATA_DIR}/${CMAKE_PROJECT_NAME}.exe
            DEPENDS ${CMAKE_PROJECT_NAME}
        )
    else()
        add_custom_target(deployapp
            COMMAND ${CMAKE_COMMAND} -E make_directory
                ${RIPOSITORY} ${DEPLOY_DIR} ${CONFIG_DIR} ${PACKAGES_DIR}
                ${APP_DATA_DIR} ${APP_META_DIR}
                ${APP_DATA_3RD_DIR}
            COMMAND ${CMAKE_COMMAND} -E copy
                ${CMAKE_BINARY_DIR}/${CMAKE_PROJECT_NAME}.exe
                ${APP_DATA_DIR}
            COMMAND ${CMAKE_COMMAND} -E copy
                ${CMAKE_SOURCE_DIR}/content/images/logo.ico
                ${APP_DATA_DIR}
            COMMAND ${CMAKE_COMMAND} -E copy
                ${CMAKE_SOURCE_DIR}/shortcut.ini
                ${APP_DATA_DIR}
            COMMAND ${CMAKE_COMMAND} -E copy
                ${CMAKE_SOURCE_DIR}/logConfig.ini
                ${APP_DATA_DIR}
            COMMAND ${CMAKE_COMMAND} -E copy
                ${CMAKE_SOURCE_DIR}/shortcutscript.qs
                ${APP_META_DIR}
            COMMAND ${CMAKE_COMMAND} -E copy
                ${CMAKE_SOURCE_DIR}/config.xml
                ${CONFIG_DIR}
            COMMAND ${CMAKE_COMMAND} -E copy
                ${CMAKE_SOURCE_DIR}/package.xml
                ${APP_META_DIR}
            COMMAND ${WINDEPLOY}
                --qmldir ${CMAKE_SOURCE_DIR}/content
                ${APP_DATA_DIR}/${CMAKE_PROJECT_NAME}.exe
            DEPENDS ${CMAKE_PROJECT_NAME}
        )
    endif()

    find_program(QTIFW binarycreator)
    if (QTIFW)
        message("the qt installer framework has been found")
        set(ApplicationsDirX64 @ApplicationsDirX64@)
        file(CONFIGURE OUTPUT ${CMAKE_SOURCE_DIR}/config.xml
            CONTENT "<?xml version='1.0' encoding='UTF-8'?>
            <Installer>
                <Name>@PROJECT_NAME@</Name>
                <Version>@PROJECT_VERSION@</Version>
                <Title>@PROJECT_NAME@ Insaller</Title>
                <Publisher>中瓴智行</Publisher>
                <StartMenuDir>GWTool</StartMenuDir>
                <TargetDir>@ApplicationsDirX64@/@PROJECT_NAME@</TargetDir>
            </Installer>"
            @ONLY
        )
        file(CONFIGURE OUTPUT ${CMAKE_SOURCE_DIR}/package.xml
            CONTENT "<?xml version='1.0' encoding='UTF-8'?>
            <Package>
                <DisplayName>@PROJECT_NAME@ Applicationn</DisplayName>
                <Description>A tool for test gateway device</Description>
                <Version>@PROJECT_VERSION@</Version>
                <ReleaseDate>@build_time@</ReleaseDate>
                <Default>true</Default>
                <Script>shortcutscript.qs</Script>
            </Package>"
            @ONLY
        )

#        file(CONFIGURE OUTPUT ${CMAKE_SOURCE_DIR}/component.xml
#            CONTENT "<?xml version='1.0' encoding='UTF-8'?>
#            <Operations>
#                <Operation name="CreateShortcut">
#                    <Argument Value=""@TargetDir@/@PROJECT_NAME@.exe"/>
#                    <Argument Value="@StartMenuDir@/@PROJECT_NAME@.lnk"/>
#                    <Argument Value="workingDirectory=@TargetDir@"/>
#                    <Argument Value="iconPath=@TargetDir@/@PROJECT_NAME@.exe"/>
#                    <Argument Value="iconId=0"/>
#                    <Argument Value="arguments=-c"/>
#                </Operation>
#            </Operations>"
#            @ONLY
#        )
        if(CMAKE_BUILD_TYPE STREQUAL "Debug")
            add_custom_target(deployappinstaller
                COMMAND ${CMAKE_COMMAND} -E copy
                    ${CMAKE_SOURCE_DIR}/config.xml
                    ${CONFIG_DIR}
                COMMAND ${CMAKE_COMMAND} -E copy
                    ${CMAKE_SOURCE_DIR}/package.xml
                    ${APP_META_DIR}
#                COMMAND ${CMAKE_COMMAND} -E copy
#                    ${CMAKE_SOURCE_DIR}/component.xml
#                    ${APP_META_DIR}
                COMMAND ${QTIFW} -c config/config.xml -p packages ${CMAKE_PROJECT_NAME}Installer_Debug_${CurVersion}.exe
                WORKING_DIRECTORY ${DEPLOY_DIR}
                DEPENDS deployapp
                SOURCES ${CMAKE_SOURCE_DIR}/config.xml
            )
        else()
            add_custom_target(deployappinstaller
                COMMAND ${CMAKE_COMMAND} -E copy
                    ${CMAKE_SOURCE_DIR}/config.xml
                    ${CONFIG_DIR}
                COMMAND ${CMAKE_COMMAND} -E copy
                    ${CMAKE_SOURCE_DIR}/package.xml
                    ${APP_META_DIR}
                COMMAND ${QTIFW} -c config/config.xml -p packages ${CMAKE_PROJECT_NAME}Installer_Release_${CurVersion}.exe
                WORKING_DIRECTORY ${DEPLOY_DIR}
                DEPENDS deployapp
                SOURCES ${CMAKE_SOURCE_DIR}/config.xml
            )
        endif()
    endif()
endif()

if (BUILD_QDS_COMPONENTS)
    include(${CMAKE_CURRENT_SOURCE_DIR}/qmlcomponents)
endif()

include(${CMAKE_CURRENT_SOURCE_DIR}/qmlmodules)

if (LINK_INSIGHT)
    include(${CMAKE_CURRENT_SOURCE_DIR}/insight)
endif ()

include(GNUInstallDirs)
install(TARGETS ${PROJECT_NAME}
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

if(CMAKE_SYSTEM_NAME MATCHES "Windows")
    message(STATUS ${CurVersion})

else()
    SET_TARGET_PROPERTIES("${PROJECT_NAME}${ProductNameSufffix}" PROPERTIES VERSION ${CurVersion} SOVERSION 1)
    message(STATUS ${CurVersion})
endif()
