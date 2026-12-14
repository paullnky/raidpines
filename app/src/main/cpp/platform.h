// Raidpines - Plattform-Schnittstelle (Android / Desktop-Test)
#pragma once
#include <string>
#include <cstdint>

void logMsg(const char* fmt, ...);
double nowSeconds();
std::string savePath();               // Verzeichnis für Spielstand + Einstellungen
void requestQuit();

struct MemInfo { long totalMB=0, availMB=0, procMB=0; };
MemInfo readMemInfo();
float readProcessCpuPercent();         // CPU-Last dieses Prozesses (alle Kerne, 100% = ein Kern)
int cpuCoreCount();

// Optional: GPU-Timer (GL_EXT_disjoint_timer_query)
struct GpuTimerFns {
    void (*gen)(int, unsigned*) = nullptr;
    void (*begin)(unsigned, unsigned) = nullptr;
    void (*end)(unsigned) = nullptr;
    void (*getObjectuiv)(unsigned, unsigned, unsigned*) = nullptr;
    void (*getObjectui64v)(unsigned, unsigned, uint64_t*) = nullptr;
};
GpuTimerFns loadGpuTimer();
