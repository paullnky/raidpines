// Plattform-Funktionen für die Desktop-Testumgebung
#include "platform.h"
#include <cstdio>
#include <cstdarg>
#include <chrono>
#include <thread>
void logMsg(const char* fmt, ...){ va_list a; va_start(a,fmt); vfprintf(stderr,fmt,a); va_end(a); fputc('\n',stderr); }
double nowSeconds(){ using namespace std::chrono; return duration<double>(steady_clock::now().time_since_epoch()).count(); }
std::string savePath(){ return "/tmp/raidpines_save"; }
void requestQuit(){}
MemInfo readMemInfo(){ MemInfo m; m.totalMB=8000; m.availMB=5000; m.procMB=300; return m; }
float readProcessCpuPercent(){ return 40; }
int cpuCoreCount(){ return (int)std::thread::hardware_concurrency(); }
GpuTimerFns loadGpuTimer(){ return GpuTimerFns(); }
