#include "Logger.h"
#include <string>
#include <iostream>
#include <memory>
#ifndef SPDLOG_HEADER_ONLY
#include <spdlog/cfg/helpers.h>
#endif
#include "spdlog/details/os.h"
#ifdef __linux__
#include "spdlog/sinks/syslog_sink.h"
#endif
#include "spdlog/sinks/daily_file_sink.h"

#ifdef _WIN32
#include <Windows.h>
#endif

#ifdef __linux__
#include <unistd.h>
#endif

#ifdef _WIN32
#define LOG_CONFIG_PATH_DEFAULT_A "c:\\logConfig.ini"
#elif __linux__
#define LOG_CONFIG_PATH_DEFAULT_A "/usr/local/etc/logConfig.ini"
#endif

#ifdef _WIN32
#define LOG_CONFIG_PATH_DEFAULT_B ".\\logConfig.ini"
#elif __linux__
#define LOG_CONFIG_PATH_DEFAULT_B "./logConfig.ini"
#endif

#define LOC_CONFIG_KEY_LOC_SWITCH "LocSwitch"
#define LOG_CONFIG_KEY_INI_INFO "IniInfo"
#define LOG_CONFIG_KEY_LOG_NAME "LogName"
#define LOG_CONFIG_KEY_LOG_PATH "Path"
#define LOG_CONFIG_KEY_LOG_LEVEL "Level"
#define LOG_CONFIG_KEY_LOG_ASYNC "Async"
#define LOG_CONFIG_KEY_BACK_TRACE "BackTrace"
#define LOG_CONFIG_KEY_PERIODIC_FLASH "PeriodicFlush"
#define LOG_CONFIG_KEY_PATTERN "Pattern"
#define LOG_CONFIG_KEY_STYLE "Style"
#define LOG_CONFIG_KEY_STYLE_VALUE_A "StyleValueA"
#define LOG_CONFIG_KEY_STYLE_VALUE_B "StyleValueB"
#define LOG_CONFIG_KEY_SINK_CONSOLE "ConsoleSink"
#define LOG_CONFIG_KEY_SINK_SYSLOG "SyslogSink"
#define LOG_CONFIG_KEY_SINK_FILE "FileSink"

#define LOG_FILE_STYLE "basic"
#define LOG_FILE_DAILY "daily"
#define LOG_FILE_ROTATING "rotating"

#define LOG_FILE_ROTATING_MAX_SIZE 1024 * 1024 * 2
#define LOG_FILE_ROTATING_MAX_NUM 8
#define LOG_FILE_DAILY_H 24
#define LOG_FILE_DAILY_M 00

namespace ZL
{

Logger::Logger()
{
    m_bInit = init();
}

bool Logger::init()
{
    // get application name to init section.
    if (!getAppName())
    {
        std::cout << "Get application name failed, initialize the log failed..." << std::endl;
        return false;
    }

    bool loadConfig = false;
    // load ini configuration by env : LOG_CONFIG_PATH
    auto env_log_config_path = spdlog::details::os::getenv("LOG_CONFIG_PATH");
    if (!env_log_config_path.empty() && m_iniReader.load(env_log_config_path))
    {
        loadConfig = true;
    }
    else if (m_iniReader.load(LOG_CONFIG_PATH_DEFAULT_A))
    {
        loadConfig = true;
    }
    else
    {

#ifdef _WIN32
        std::string filePath = m_exeDir + "\\" + LOG_CONFIG_PATH_DEFAULT_B;
        loadConfig = m_iniReader.load(filePath);
#elif __linux__
        loadConfig = m_iniReader.load(LOG_CONFIG_PATH_DEFAULT_B);
#endif
    }
    if (!loadConfig)
    {
        std::cout << "Load log ini config file failed, initialize the log failed..." << std::endl;
        return false;
    }

    // parse parmeters in section.
    if (!parseIniParmeter())
    {
        std::cout << "Parse ini parameters failed, initialize the log failed..." << std::endl;
        return false;
    }

    // init logger sink.
    if (!initLogSinks())
    {
        std::cout << "Initilize ini log sinks failed, initialize the log failed..." << std::endl;
        return false;
    }

    // init logger
    if(!initLogger())
    {
        std::cout << "Initilize ini log failed, initialize the log failed..." << std::endl;
        return false;
    }
    return true;
}

bool Logger::isInit()
{
    return m_bInit;
}

bool Logger::getAppName()
{
#ifdef _WIN32
    char buffer[MAX_PATH];
    GetModuleFileNameA(NULL, buffer, MAX_PATH);

    std::string fullPath(buffer);
    std::string appName = fullPath.substr(fullPath.find_last_of("\\/") + 1);

    appName = appName.substr(0, appName.find_first_of('.'));
    std::cout << "Application name: " << appName << std::endl;
    m_appName = appName;

    std::string directory = fullPath.substr(0, fullPath.find_last_of("\\/"));
    m_exeDir = directory;
#endif

#ifdef __linux__
    char buffer[1024] = {'\0'};
    readlink("/proc/self/exe", buffer, sizeof(buffer) - 1);
    buffer[sizeof(buffer) - 1] = '\0';

    std::string fullPath(buffer);
    std::string appName = fullPath.substr(fullPath.find_last_of("/") + 1);

    std::cout << "Application name: " << appName << std::endl;
    m_appName = appName;
    std::string directory = fullPath.substr(0, fullPath.find_last_of("/"));
    m_exeDir = directory;
#endif

    if (m_appName.length() > 0)
    {
        return true;
    }
    else
    {
        std::cout << "Init section failed: " << std::endl;
        return false;
    }
}

std::string Logger::getIniValue(const std::string &key, const std::string &defaultValue, bool bLower)
{
    std::string iniValue;
    iniValue = m_iniReader.getValue(m_appName, key, defaultValue);
    if (bLower){
        iniValue = spdlog::cfg::helpers::to_lower_(iniValue);
    }
    return iniValue;
}

/**
  # AppName是当前运行进程的名字SECTION,该配置文件支持多进程配置。
  [AppName]
  # 日志格式常量开关，打开后会打印文件名称和行号__LINE__, __FILE__ false(默认关闭)
  LocSwitch=false
  # 是否在控制台输出INI配置信息-检测设置信息是否正确，默认关闭（false）
  IniInfo=false
  # 日志名称会显示在打印日志里面用于区分不同日志信息/查询关键字作用
  # 例如：[22:56:26 -07:00] [zllog] [critical] [thread 64748] this is a critical message 22 2.222 hello world
  LogName=zllog
  # 日志文件存放路径
  Path=./test.log
  # 日志等级 :
  # trace: 0
  # debug: 1
  # info : 2
  # warning : 3
  # error : 4
  # critical : 5
  # off : 6
  Level=info
  # 是否是异步记录文件
  Async=yes
  # 是否开启BackTrace
  BackTrace=yes
  # 是否开启周期性刷新，value代表周期性时间，单位为秒,为空则不设置
  PeriodicFlush=3
  # 自定义日志格式
  #%l：日志级别
  #%L：日志级别（全大写）
  #%n：日志记录器名称
  #%t：线程ID
  #%v：日志消息
  #%s：源文件名（不带路径）
  #%S：源文件名（带路径）
  #%!：完整源文件路径
  #%f：函数名
  #%#：行号
  #%r：相对时间（秒）
  #%R：相对时间（毫秒）
  #%D：日期（YYYY-MM-DD）
  #%T：时间（HH:MM:SS）
  #%z：时间偏移
  #%E：线程启用标志
  #%n：换行符
  Pattern=[%H:%M:%S %z]-[%n]-[%^---%L---%$]-[thread %t]
  # 日志风格，包括：basic（基本类型） / daily（每日风格）/ rotating（轮询风格）风格
  # 说明：
  # 如果风格是basic，则StyleValueA和StyleValueB无效
  # 如果是风格daily，则StyleValueA和StyleValueB代表24小时制的具体时间，StyleValueA：单位小时；StyleValueB：单位分钟；例如12：30(am)
  # 如果是份个股rotating，则StyleValueA代表日志文件最大size(单位是字节-byte)，StyleValueB代表日志文件个数
  Style=basic
  StyleValueA=1024
  StyleValueB=2
  # 日志种类开关，日志支持console/syslog/file等当设置对应值为yes，则开启对应种类的日志支持，例如：ConsoleSink=yes开启控制台打印支持。
  ConsoleSink=yes
  SyslogSink=yes
  FileSink=yes
  */
bool Logger::parseIniParmeter()
{
    // check section.
    if (!m_iniReader.checkSection(m_appName))
        return false;

    // parse LOG_CONFIG_KEY_INI_INFO--[IniInfo]
    std::string iniInfo;
    bool bShowIniInfo = false;
    iniInfo = getIniValue(LOG_CONFIG_KEY_INI_INFO, "false");
    if (iniInfo == "true")
    {
        bShowIniInfo = true;
    }
    if(bShowIniInfo){
        std::cout << "[IniInfo]: "
                  << "IniInfo=" << iniInfo << std::endl;
    }

    // parse LOG_CONFIG_KEY_LOG_NAME--[LogName]
    std::string logName;
    logName= getIniValue(LOG_CONFIG_KEY_LOG_NAME, "", false);
    if(logName.length() > 0) {
        m_logName = logName;
    }
    if(bShowIniInfo){
        std::cout << "[IniInfo]: "
                  << "LogName=" << logName << std::endl;
    }

    // parse LOC_CONFIG_KEY_LOC_SWITCH--[LocSwitch]
    std::string locSwitch;
    locSwitch = getIniValue(LOC_CONFIG_KEY_LOC_SWITCH, "false");
    if (locSwitch == "true")
    {
        m_bLocSwitch = true;
    }
    if(bShowIniInfo){
        std::cout << "[IniInfo]: "
                  << "LocSwitch=" << locSwitch << std::endl;
    }

    // parse LOG_CONFIG_KEY_LOG_PATH--[Path]
    std::string logFilePath;
    logFilePath = getIniValue(LOG_CONFIG_KEY_LOG_PATH, "./GWToolApp.log", false);
    if (logFilePath.length() > 0)
    {
        m_logFilePath = logFilePath;
    }
    if(bShowIniInfo){
        std::cout << "[IniInfo]: "
                  << "Path=" << logFilePath << std::endl;
    }


    // parse level LOG_CONFIG_KEY_LOG_LEVEL--[Level]
    std::string iniLevelName;
    iniLevelName = getIniValue(LOG_CONFIG_KEY_LOG_LEVEL, "info");
    auto level = spdlog::level::from_str(iniLevelName);
    m_loglevel = level;
    if(bShowIniInfo){
        std::cout << "[IniInfo]: "
                  << "Level=" << iniLevelName << std::endl;
    }

    // Parse Async LOG_CONFIG_KEY_LOG_ASYNC--[Async]
    std::string iniAsync;
    iniAsync = getIniValue(LOG_CONFIG_KEY_LOG_ASYNC);
    if (iniAsync == "yes")
    {
        m_bAsync = true;
    }
    if(bShowIniInfo){
        std::cout << "[IniInfo]: "
                  << "Async=" << iniAsync << std::endl;
    }


    // Parse BackTace LOG_CONFIG_KEY_BACK_TRACE --[BackTrace]
    std::string iniBackTrace;
    iniBackTrace = getIniValue(LOG_CONFIG_KEY_BACK_TRACE);
    if (iniBackTrace == "yes")
    {
        m_bBackTrace = true;
    }
    if(bShowIniInfo){
         std::cout << "[IniInfo]: "
             << "BackTrace=" << iniBackTrace << std::endl;
    }
    // Parse PeriodicFlush LOG_CONFIG_KEY_PERIODIC_FLASH--[PeriodicFlush]
    std::string iniPeriodicFlush;
    iniPeriodicFlush = getIniValue(LOG_CONFIG_KEY_PERIODIC_FLASH);
    m_periodicFlush = std::stoi(iniPeriodicFlush);
    if(bShowIniInfo){
        std::cout << "[IniInfo]: "
                  << "PeriodicFlush=" << m_periodicFlush << std::endl;
    }
    // Parse Pattern LOG_CONFIG_KEY_PATTERN--[Pattern]
    std::string iniPattern;
    iniPattern = getIniValue(LOG_CONFIG_KEY_PATTERN, "", false);
    m_logPattern = iniPattern;
    if(bShowIniInfo){
        std::cout << "[IniInfo]: "
                  << "Pattern=" << iniPattern << std::endl;
    }

    // Parse Style LOG_CONFIG_KEY_STYLE--[Style]
    std::string iniStyle;
    iniStyle = getIniValue(LOG_CONFIG_KEY_STYLE);
    if (iniStyle.length() > 0)
    {
        m_logFileStyle = iniStyle;
    }
    if(bShowIniInfo){
        std::cout << "[IniInfo]: "
                  << "Style=" << iniStyle << std::endl;
    }
    // Parse StyleValueA LOG_CONFIG_KEY_STYLE_VALUE_A--[StyleValueA]
    std::string iniStyleValueA;
    iniStyleValueA = getIniValue(LOG_CONFIG_KEY_STYLE_VALUE_A);
    m_styleValueA = iniStyleValueA;
    if(bShowIniInfo){
        std::cout << "[IniInfo]: "
                  << "StyleValueA=" << m_styleValueA << std::endl;
    }
    // Parse StyleValueB LOG_CONFIG_KEY_STYLE_VALUE_B--[StyleValueB]
    std::string iniStyleValueB;
    iniStyleValueB = getIniValue(LOG_CONFIG_KEY_STYLE_VALUE_B);
    m_styleValueB = iniStyleValueB;
    if(bShowIniInfo){
        std::cout <<  "[IniInfo]: "
              << "StyleValueB=" << m_styleValueB << std::endl;
    }
    // Parse ConsoleSink  LOG_CONFIG_KEY_SINK_CONSOLE [ConsoleSink]
    std::string iniConsolSink;
    iniConsolSink = getIniValue(LOG_CONFIG_KEY_SINK_CONSOLE);
    if (iniConsolSink == "yes")
    {
        m_bConsoleSink = true;
    }
    if(bShowIniInfo){
        std::cout << "[IniInfo]: "
                  << "ConsolSink=" << m_bConsoleSink << std::endl;
    }
    // Parse SyslogSink  LOG_CONFIG_KEY_SINK_SYSLOG [SyslogSink]
    std::string iniSyslogSink;
    iniSyslogSink = getIniValue(LOG_CONFIG_KEY_SINK_SYSLOG);
    if (iniSyslogSink == "yes")
    {
        m_bSyslogSink = true;
    }
    if(bShowIniInfo){
        std::cout << "[IniInfo]: "
              << "SyslogSink=" << m_bSyslogSink << std::endl;
     }
    // Parse FileSink  LOG_CONFIG_KEY_SINK_FILE [FileSink]
    std::string iniFileSink;
    iniFileSink = getIniValue(LOG_CONFIG_KEY_SINK_FILE);
    if (iniFileSink == "yes")
    {
        m_bFileSink = true;
    }
    if(bShowIniInfo){
        std::cout << "[IniInfo]: "
              << "FileSink=" << m_bFileSink << std::endl;
    }
    return true;
}

bool Logger::initLogSinks()
{
    spdlog::sink_ptr pConsoleSink = nullptr;
    spdlog::sink_ptr pSyslogSink = nullptr;
    spdlog::sink_ptr pFileSink = nullptr;
    std::vector<spdlog::sink_ptr> sinks;
    if (m_bConsoleSink)
    {
        if (m_bAsync)
        {
            pConsoleSink = std::make_shared<spdlog::sinks::stdout_color_sink_mt>();
        }else {
            pConsoleSink = std::make_shared<spdlog::sinks::stdout_color_sink_st>();
        }

        if (pConsoleSink)
            sinks.push_back(pConsoleSink);
    }
#ifdef __linux__
    if (m_bSyslogSink)
    {
        std::string ident = "zllog-syslog";

        if (m_bAsync)
        {
            pSyslogSink = std::make_shared<spdlog::sinks::syslog_sink_mt>(ident, 0, LOG_USER, false);
        }else {
            pSyslogSink = std::make_shared<spdlog::sinks::syslog_sink_st>(ident, 0, LOG_USER, false);
        }
        if (pSyslogSink)
            sinks.push_back(pSyslogSink);
    }
#endif
    if (m_bFileSink)
    {
        if (m_logFileStyle == LOG_FILE_ROTATING)
        {
            long valueA = 0;
            if (m_styleValueA.length() <= 0)
            {
                valueA = LOG_FILE_ROTATING_MAX_SIZE;
            }
            else
            {
                valueA = std::stol(m_styleValueA);
            }

            int valueB = 0;
            if (m_styleValueB.length() <= 0)
            {
                valueB = LOG_FILE_ROTATING_MAX_NUM;
            }
            else
            {
                valueB = std::stoi(m_styleValueB);
            }
            if (m_bAsync)
            {
                pFileSink = std::make_shared<spdlog::sinks::rotating_file_sink_mt>(m_logFilePath, valueA, valueB);
            }else {
                pFileSink = std::make_shared<spdlog::sinks::rotating_file_sink_st>(m_logFilePath, valueA, valueB);
            }

        }
        else if (m_logFileStyle == LOG_FILE_DAILY)
        {
            long valueA = 0;
            if (m_styleValueA.length() <= 0)
            {
                valueA = LOG_FILE_DAILY_H;
            }
            else
            {
                valueA = std::stol(m_styleValueA);
            }

            int valueB = 0;
            if (m_styleValueB.length() <= 0)
            {
                valueB = LOG_FILE_DAILY_M;
            }
            else
            {
                valueB = std::stoi(m_styleValueB);
            }

            if (m_bAsync)
            {
                pFileSink = std::make_shared<spdlog::sinks::daily_file_sink_mt>(m_logFilePath, valueA, valueB, false, 0);
            }else {
                pFileSink = std::make_shared<spdlog::sinks::daily_file_sink_st>(m_logFilePath, valueA, valueB, false, 0);
            }
        }
        else
        {
            if (m_bAsync)
            {
                pFileSink = std::make_shared<spdlog::sinks::basic_file_sink_mt>(m_logFilePath, true);

            }else {
                pFileSink = std::make_shared<spdlog::sinks::basic_file_sink_st>(m_logFilePath, true);
            }
        }

        if (pFileSink)
            sinks.push_back(pFileSink);
    }

    if (m_bAsync && sinks.size() > 0)
    {
        spdlog::init_thread_pool(8192, 1);
        m_asyncLogger = std::make_shared<spdlog::async_logger>(m_logName, sinks.begin(), sinks.end(), spdlog::thread_pool(), spdlog::async_overflow_policy::block);
    }

    if (!m_bAsync && sinks.size() > 0)
    {
        m_syncLogger = std::make_shared<spdlog::logger>(m_logName, sinks.begin(), sinks.end());
    }

    if (m_bAsync && m_asyncLogger == nullptr)
    {
        return false;
    }
    if (!m_bAsync && m_syncLogger == nullptr)
    {
        return false;
    }

    return true;
}

bool Logger::initLogger()
{
    if (m_periodicFlush != 0)
    {
        spdlog::flush_every(std::chrono::milliseconds(m_periodicFlush));
    }
    if (m_bAsync)
    {
        m_asyncLogger->set_level(m_loglevel);
        //spdlog::register_logger(m_asyncLogger);
        spdlog::set_default_logger(m_asyncLogger);
    }
    else
    {
        m_syncLogger->set_level(m_loglevel);
        //spdlog::register_logger(m_syncLogger);
        spdlog::set_default_logger(m_syncLogger);
    }

    if(!m_logPattern.empty()) {
        spdlog::set_pattern(m_logPattern);
    }

    return true;
}

std::shared_ptr<spdlog::logger> Logger::getLogger()
{
    if(m_asyncLogger)
    {
        return m_asyncLogger;
    }else
    {
        return m_syncLogger;
    }
}

} // namespace ZL
