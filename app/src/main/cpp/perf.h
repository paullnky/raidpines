// Raidpines - Leistungsanzeige: FPS, CPU-/GPU-Zeit, RAM, Engpass-Erkennung
#pragma once
#include "platform.h"
#include "gl_inc.h"
#include <string>

class PerfMonitor {
public:
    float fps=0, frameMs=0, cpuMs=0, gpuMs=0; bool gpuTimerAvailable=false;
    float cpuLoad=0; MemInfo mem; int cores=1;
    std::string bottleneck="-", hint="";
    float targetMs=16.7f;
    void init();
    void beginFrame();            // vor Update
    void markCpuDone();           // nach dem Absenden aller Zeichenbefehle
    void beginGpu(); void endGpu();
    void endFrame(float dt);      // nach dem Tausch der Puffer
    bool wantFinishSample()const{ return !gpuTimerAvailable && (frameNo%15==0); }
    void setFinishSample(float ms){ finishMs=ms; }
private:
    GpuTimerFns gt; unsigned q[3]={0,0,0}; int qi=0; bool qActive=false; int qUsed=0;
    double t0=0, tCpu=0; float acc=0; int frames=0; float accCpu=0, accGpu=0; int nGpu=0;
    float memTimer=0; long frameNo=0; float finishMs=0;
    void analyze();
};
