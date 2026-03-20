/**
* @file         Log.h
* @brief        Define the interface of logger.
* @details      like :logInfo("this is a info message Support for floats {:03.2f}", 1.23456);
* @note         before you use the API ,you should configurate the INI file.
* @author       xu.qiang@zlingsmart.com
* @date         2023-06-21
* @version      v1.0.0
* @copyright    Copyright (c) 2022, zlingsmart Corporation.
**********************************************************************************
* @attention
*
* @par modity log:
* <table>
* <tr><th>Date        <th>Version  <th>Author    <th>Description
* <tr><td>2022/02/10  <td>v0.0.1   <td>          <td>Create
* </table>
*
**********************************************************************************
*/
#pragma once
#include <stdarg.h>
#include <cstdarg>
#ifndef SPDLOG_ACTIVE_LEVEL
#define SPDLOG_ACTIVE_LEVEL SPDLOG_LEVEL_TRACE
#endif
#include "Logger.h"


#define logTrace(fmt, ...) ZL::Logger::getInstance().trace(fmt, ##__VA_ARGS__)
#define logDebug(fmt, ...) ZL::Logger::getInstance().debug(fmt, ##__VA_ARGS__)
#define logInfo(fmt, ...) ZL::Logger::getInstance().info(fmt, ##__VA_ARGS__)
#define logWarn(fmt, ...) ZL::Logger::getInstance().warn(fmt, ##__VA_ARGS__)
#define logError(fmt, ...) ZL::Logger::getInstance().error(fmt, ##__VA_ARGS__)
#define logCritical(fmt, ...) ZL::Logger::getInstance().critical(fmt, ##__VA_ARGS__)
