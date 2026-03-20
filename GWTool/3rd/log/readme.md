```
          $$\ $$\                                                                        $$\     
          $$ |\__|                                                                       $$ |    
$$$$$$$$\ $$ |$$\ $$$$$$$\   $$$$$$\         $$$$$$$\ $$$$$$\$$$$\   $$$$$$\   $$$$$$\ $$$$$$\   
\____$$  |$$ |$$ |$$  __$$\ $$  __$$\       $$  _____|$$  _$$  _$$\  \____$$\ $$  __$$\\_$$  _|  
  $$$$ _/ $$ |$$ |$$ |  $$ |$$ /  $$ |      \$$$$$$\  $$ / $$ / $$ | $$$$$$$ |$$ |  \__| $$ |    
 $$  _/   $$ |$$ |$$ |  $$ |$$ |  $$ |       \____$$\ $$ | $$ | $$ |$$  __$$ |$$ |       $$ |$$\ 
$$$$$$$$\ $$ |$$ |$$ |  $$ |\$$$$$$$ |      $$$$$$$  |$$ | $$ | $$ |\$$$$$$$ |$$ |       \$$$$  |
\________|\__|\__|\__|  \__| \____$$ |      \_______/ \__| \__| \__| \_______|\__|        \____/ 
                            $$\   $$ |                                                           
                            \$$$$$$  |                                                           
                             \______/                                                            

```
                     
# 说明

- 本项目是基础平台化日志库,采用C++17进行开发。    
- 该版本只包含项目中常用的一些功能。  
# 功能

- 支持INI配置文件
- 非常快（请参阅下面的基准测试）。
- 仅标头或已编译标头
- 功能丰富的格式，使用优秀的 fmt 库。
- 异步模式（可选）
- 自定义格式。
- 多/单线程记录器。
- 各种日志目标：
- 轮换日志文件。
- 每日日志文件。
- 控制台日志记录（支持颜色）。
- 系统日志。
- 视窗事件日志。
- Windows 调试器 （）。OutputDebugString(..)
- 记录到 Qt 小部件（示例）。
- 可通过自定义日志目标轻松扩展。
- 日志过滤 - 可以在运行时和编译时修改日志级别。
- 支持从 argv 或环境变量加载日志级别。
- 回溯支持 - 将调试消息存储在环形缓冲区中，并在以后按需显示。

# 平台

Linux, FreeBSD, OpenBSD, Solaris, AIX  
Windows (msvc 2013+, cygwin)  
macOS (clang 3.5+)  
Android  

# 日志框架

## 日志种类
日志按类型分为：  
- console
- syslog
- file  

console：控制台输出 ini配置字段为[ConsoleSink]；  
syslog：输出到syslog ini配置字段为[SyslogSink];  
file: 输出到文件 ini配置字段为[FileSink];  
## 日志等级
目前日志等级分为:
- trace    
- debug  
- info  
- warn  
- error  
- critical  

由低到高五个等级。等级越低显示的类型越多。ini配置字段为[Level];


## 日志接口
日志接口定义和等级定义对应：
- logTrace 
- logDebug  
- logInfo  
- logWarn  
- logError  
- logCritical  

## 日志格式
- 支持fmt格式  
- 支持自定义日志格式  ini配置字段为[Pattern]  
```  
例如:Pattern=[%H:%M:%S %z]-[%n]-[%^---%L---%$]-[thread %t]
```  

# 编译安装

```
mkdir build
cd build
cmake ..
sudo make install
```
默认安装路径：  

头文件目录  
```
/usr/local/include/log  
```
库文件目录    
```
/usr/local/lib/
```
# INI配置文件详细说明

```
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
  Pattern=[%Y-%m-%d %H:%M:%S.%e %z] [%n] [%l] [thread %t][%s:%#]: %v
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
```
## 参考配置

![image](./example/INI.png)

# 基本用法

```
  int a= 22;
  float b = 2.222;
  std::string c = "hello";
  const char * d = "world";
  logTrace("this is a trace message {} {} {} {:08d}", a, b, c, 12);
  logDebug("this is a debug message Support for int: {0:d};  hex: {0:x};  oct: {0:o}; bin: {0:b}", 42);
  logInfo("this is a info message Support for floats {:03.2f}", 1.23456);
  logWarn("this is a warnning message Positional args are {1} {0}..", "too", "supported");
  logError("this is a error message {:<30}", "left aligned");
  logCritical("this is a critical message {} {} {} {}", a, b, c, d);
```
```
[2023-06-26 22:56:26.035] [zllog] [trace] this is a trace message 22 2.222 hello 00000012
[2023-06-26 22:56:26.036] [zllog] [debug] this is a debug message Support for int: 42;  hex: 2a;  oct: 52; bin: 101010
[2023-06-26 22:56:26.037] [zllog] [info] this is a info message Support for floats 1.23
[2023-06-26 22:56:26.038] [zllog] [warning] this is a warnning message Positional args are supported too..
[2023-06-26 22:56:26.039] [zllog] [error] this is a error message left aligned                  
[2023-06-26 22:56:26.040] [zllog] [critical] this is a critical message 22 2.222 hello world  
```
# 集成方式
## CMake项目集成方式

详细请参考example项目的CMakeLists.txt

```

# find log library
find_package(log COMPONENTS thread REQUIRED)
message(STATUS "log path ${LOG_INSTALL_DIR}")
include_directories(${LOG_INCLUDE_DIRS})
link_directories(${LOG_INSTALL_DIR}/lib)
# end


# add log library
target_link_libraries(${PROJECT_NAME} PRIVATE log pthread)
# end

```
## 头文件引用集成方式

直接引用项目头文件即可:

include_directories(Log文件路径/3rd/include)  
include_directories(Log文件路径/include)

代码中：
```
#include "Log.h"
```

# 基准

以下是在 Ubuntu 64 位、英特尔 i7-4770 CPU @ 3.40GHz 中完成的一些基准测试
```

同步模式

[info] **************************************************************
[info] Single thread, 1,000,000 iterations
[info] **************************************************************
[info] basic_st         Elapsed: 0.17 secs        5,777,626/sec
[info] rotating_st      Elapsed: 0.18 secs        5,475,894/sec
[info] daily_st         Elapsed: 0.20 secs        5,062,659/sec
[info] empty_logger     Elapsed: 0.07 secs       14,127,300/sec
[info] **************************************************************
[info] C-string (400 bytes). Single thread, 1,000,000 iterations
[info] **************************************************************
[info] basic_st         Elapsed: 0.41 secs        2,412,483/sec
[info] rotating_st      Elapsed: 0.72 secs        1,389,196/sec
[info] daily_st         Elapsed: 0.42 secs        2,393,298/sec
[info] null_st          Elapsed: 0.04 secs       27,446,957/sec
[info] **************************************************************
[info] 10 threads, competing over the same logger object, 1,000,000 iterations
[info] **************************************************************
[info] basic_mt         Elapsed: 0.60 secs        1,659,613/sec
[info] rotating_mt      Elapsed: 0.62 secs        1,612,493/sec
[info] daily_mt         Elapsed: 0.61 secs        1,638,305/sec
[info] null_mt          Elapsed: 0.16 secs        6,272,758/sec

异步模式

[info] -------------------------------------------------
[info] Messages     : 1,000,000
[info] Threads      : 10
[info] Queue        : 8,192 slots
[info] Queue memory : 8,192 x 272 = 2,176 KB 
[info] -------------------------------------------------
[info] 
[info] *********************************
[info] Queue Overflow Policy: block
[info] *********************************
[info] Elapsed: 1.70784 secs     585,535/sec
[info] Elapsed: 1.69805 secs     588,910/sec
[info] Elapsed: 1.7026 secs      587,337/sec
[info] 
[info] *********************************
[info] Queue Overflow Policy: overrun
[info] *********************************
[info] Elapsed: 0.372816 secs    2,682,285/sec
[info] Elapsed: 0.379758 secs    2,633,255/sec
[info] Elapsed: 0.373532 secs    2,677,147/sec

```


谢谢~
