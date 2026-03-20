/**
* @file         Logger.h
* @brief        the log singleton,
* @details      It initialise with INI configuration
*               the logger can be automatically initialized.
* @note         section is your application name in ini configuration.
* @author       xu.qiang@zlingsmart.com
* @date         2023-06-16
* @version      v0.0.1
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
#include "IniReader.h"
#include "spdlog/spdlog.h"
#include "spdlog/cfg/env.h"  // support for loading levels from the environment variable
#include "spdlog/fmt/ostr.h" // support for user defined types
#include "spdlog/async.h"
#include "spdlog/sinks/basic_file_sink.h"
#include "spdlog/sinks/stdout_color_sinks.h"
#include "spdlog/sinks/rotating_file_sink.h"
#include "spdlog/common.h"



#include <stdarg.h>
namespace ZL
{

class IniReader;
class Logger
{
public:
    static Logger &getInstance()
    {
        static Logger instance;
        return instance;
    }

    Logger(const Logger &) = delete;
    Logger &operator=(const Logger &) = delete;
    ~Logger(){
        this->getLogger()->flush();
        spdlog::drop_all();
    }
    /// @brief get the logger handler.
    std::shared_ptr<spdlog::logger> getLogger();
    /**
     * @brief whether initialize the content of ini configuration.
     * @return true: success false: failed.
     */
    bool isInit();

    template<typename... Args>
    void trace(fmt::format_string<Args...> fmt, Args &&...args)
    {
        if(m_bInit){
            if(m_bLocSwitch){
                SPDLOG_LOGGER_TRACE(this->getLogger(), fmt, args...);
            }else {
                this->getLogger()->trace(fmt, args...);
            }
        }
    }

    template<typename... Args>
    void debug(fmt::format_string<Args...> fmt, Args &&...args)
    {
        if(m_bInit){
            if(m_bLocSwitch){
                SPDLOG_LOGGER_DEBUG(this->getLogger(), fmt, args...);
            }else {
                this->getLogger()->debug(fmt, args...);
            }
        }
    }

    template<typename... Args>
    void info(fmt::format_string<Args...> fmt, Args &&...args)
    {
        if(m_bInit){
            if(m_bLocSwitch){
                SPDLOG_LOGGER_INFO(this->getLogger(), fmt, args...);
            }else {
                this->getLogger()->info(fmt, args...);
            }
        }
    }

    template<typename... Args>
    void warn(fmt::format_string<Args...> fmt, Args &&...args)
    {
        if(m_bInit){
            if(m_bLocSwitch){
                SPDLOG_LOGGER_WARN(this->getLogger(), fmt, args...);
            }else {
                this->getLogger()->warn(fmt, args...);
            }
        }
    }

    template<typename... Args>
    void error(fmt::format_string<Args...> fmt, Args &&...args)
    {
        if(m_bInit){
            if(m_bLocSwitch){
                SPDLOG_LOGGER_ERROR(this->getLogger(), fmt, args...);
            }else {
                this->getLogger()->error(fmt, args...);
            }
        }
    }

    template<typename... Args>
    void critical(fmt::format_string<Args...> fmt, Args &&...args)
    {
        if(m_bInit){
            if(m_bLocSwitch){
                SPDLOG_LOGGER_CRITICAL(this->getLogger(), fmt, args...);
            }else {
                this->getLogger()->critical(fmt, args...);
            }
        }
    }
private:
    Logger();
    /**
     * @brief initialize the content of ini configuration.
     * @detail do load ini file , get env value , deal with ini configuration values, and so on.
     * @return true: success false: failed.
     */
    bool init();
private:
    /**
     * @brief initialize the section of ini configuration.
     * @detail the section is your application's name that you set in ini configuration.
     * @return true: success false: failed.
     *
     * @note "[section]" in ini configuration.
     */
    bool getAppName();

    /**
     * @brief common function.
     * @detail get value from ini by key
     * @param key ini config key
     * @param defaultValue if there is no value in ini then return it.
     * @param bLower :whether set the value to lower latter.
     * @return key-value 's value
     *
     */
    std::string getIniValue(const std::string &key, const std::string &defaultValue = "", bool bLower = true);

    /**
     * @brief parse the parmeters in  ini configuration.
     * @return true: success false: failed.
     *
     * @note "[section]" under setion that you have get it.
     */
    bool parseIniParmeter();

    /**
     * @brief initialize log sinks.
     * @detail like console sink ,file sink and so on.
     * @return true: success false: failed.
     *
     * @note "[console=yes]" yes : open ; no: close.--open the console sink switch.
     *       "[syslog=yes]" yes : open ; no: close.--open the syslog sink switch.
     *       "[file=yes]" yes : open ; no: close.--open the file sink switch.
     *       "[asyncfile=yes]" yes : open ; no: close.--open the asyncfile sink switch.
     *       "[callback=yes]" yes : open ; no: close.--open the asyncfile sink switch.
     */
    bool initLogSinks();

    /**
     * @brief initialize log logger.
     * @detail level ,register logger.
     * @return true: success false: failed.
     */
    bool initLogger();
private:
    /// @brief INI reader item.
    ZL::IniReader m_iniReader;
    /// @brief whether initialize successfully.
    bool m_bInit = false;

private:
    /// @brief the logger sinks array.
    std::vector<spdlog::sink_ptr> m_sinks;
    /// @brief async spdlogger.
    std::shared_ptr<spdlog::async_logger> m_asyncLogger;
    /// @brief sync spdlogger.
    std::shared_ptr<spdlog::logger> m_syncLogger;
private:
    /// INI congiguration content value.

    /// @brief the section in your ini configuration which is your application name.--[section]
    std::string m_appName = "";
    /// @brief the log SPDLOG_CONSTEXPR switch ,you can printf __LINE__, __FILE__
    bool m_bLocSwitch = false;
    /// @brief whether use aync file sink.--[Async=yes]
    bool m_bAsync = false;
    /// @brief whether open backtrace switch.--[BackTrace=yes]
    bool m_bBackTrace = false;
    /// @brief whether open Periodic flush switch.--[PeriodicFlush=${number}]
    int m_periodicFlush = 3;
    /// @brief whether open console sink switch to print log in console.
    bool m_bConsoleSink = false;
    /// @brief whether open file sink switch to write log in file.
    bool m_bFileSink = false;
    /// @brief whether open syslog sink switch to write log in syslog.
    bool m_bSyslogSink = false;

    /// @brief log level.--[level=info]
    spdlog::level::level_enum m_loglevel = spdlog::level::level_enum::info;
    /// @brief log pattern.--[pattern=[%H:%M:%S %z] [%n] [%^---%L---%$] [thread %t] %v]
    std::string m_logPattern = "";
    /// @brief log file style : basic / daily/ rotating--[FileStyle=basic]
    std::string m_logFileStyle = "basic";
    /// @brief 如果是风格daily，则StyleValueA和StyleValueB代表24小时制的具体时间，StyleValueA：单位小时；
    /// @brief 如果是份个股rotating，则StyleValueA代表日志文件最大size(单位是字节-byte)
    std::string m_styleValueA;
    /// @brief 如果是风格daily，则StyleValueA和StyleValueB代表24小时制的具体时间，StyleValueB：单位分钟；例如12：30(am)
    /// @brief 如果是份个股rotating，StyleValueB代表日志文件个数
    std::string m_styleValueB;
    /// @brief the path to save log file .--[AppName.log].
    std::string m_logFilePath = "";
    /// @brief the log name which can record in your log.
    std::string m_logName = "zllog";
    /// @brief current exe directory.
    std::string m_exeDir = "";
};
} // ZL
