#include <iostream>
#include "log/Log.h"

using namespace std;

int main(int args, char** argv){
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

  // Set global log level to info
   spdlog::set_level(spdlog::level::info); 
  // // change log pattern
   spdlog::set_pattern("[%H:%M:%S %z] [%n] [%^---%L---%$] [thread %t] %v");

  logTrace("this is a trace message {} {} {} {:08d}", a, b, c, 12);
  logDebug("this is a debug message Support for int: {0:d};  hex: {0:x};  oct: {0:o}; bin: {0:b}", 42);
  logInfo("this is a info message Support for floats {:03.2f}", 1.23456);
  logWarn("this is a warnning message Positional args are {1} {0}..", "too", "supported");
  logError("this is a error message {:<30}", "left aligned");
  logCritical("this is a critical message {} {} {} {}", a, b, c, d);
  return 0;
}