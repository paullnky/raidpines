// Raidpines - Leistungsanzeige
#include "perf.h"
#include <cstring>
#include <cstdio>

void PerfMonitor::init(){
    cores=cpuCoreCount();
    const char* ext=(const char*)glGetString(GL_EXTENSIONS);
    if(ext && std::strstr(ext,"GL_EXT_disjoint_timer_query")){
        gt=loadGpuTimer();
        if(gt.gen&&gt.begin&&gt.end&&gt.getObjectuiv&&gt.getObjectui64v){ gt.gen(3,q); gpuTimerAvailable=true; }
    }
    mem=readMemInfo();
}
void PerfMonitor::beginFrame(){ t0=nowSeconds(); frameNo++; }
void PerfMonitor::markCpuDone(){ tCpu=nowSeconds(); accCpu+=(float)((tCpu-t0)*1000); }
void PerfMonitor::beginGpu(){
    if(!gpuTimerAvailable) return;
    // vorherige Abfrage auslesen (2 Bilder alt, damit nicht gewartet werden muss)
    int rd=(qi+1)%3; unsigned avail=0;
    if(qUsed>=3){ gt.getObjectuiv(q[rd],GL_QUERY_RESULT_AVAILABLE_EXT,&avail);
        if(avail){ uint64_t ns=0; gt.getObjectui64v(q[rd],GL_QUERY_RESULT_EXT,&ns); accGpu+=ns/1e6f; nGpu++; } }
    gt.begin(GL_TIME_ELAPSED_EXT,q[qi]); qActive=true;
}
void PerfMonitor::endGpu(){ if(!qActive) return; gt.end(GL_TIME_ELAPSED_EXT); qActive=false; qi=(qi+1)%3; qUsed++; }

void PerfMonitor::endFrame(float dt){
    acc+=dt; frames++;
    if(!gpuTimerAvailable && finishMs>0){ accGpu+=finishMs+0.0f; nGpu++; finishMs=0; }
    memTimer+=dt;
    if(acc>=0.5f){
        fps=frames/acc; frameMs=acc*1000/frames; cpuMs=accCpu/frames;
        if(nGpu>0) gpuMs=accGpu/nGpu;
        acc=0; frames=0; accCpu=0; accGpu=0; nGpu=0;
        analyze();
    }
    if(memTimer>=1.0f){ memTimer=0; mem=readMemInfo(); cpuLoad=readProcessCpuPercent(); }
}

void PerfMonitor::analyze(){
    bool slow = frameMs > targetMs*1.15f;
    bool ramLow = mem.totalMB>0 && (mem.availMB < 350 || mem.availMB < mem.totalMB/12);
    if(ramLow){ bottleneck="Arbeitsspeicher (RAM)"; hint="Wenig freier RAM. Andere Apps schließen, Sichtweite senken."; return; }
    if(!slow){ bottleneck="Kein Engpass"; hint="Das Spiel läuft im Ziel-Bildratenbereich."; return; }
    // GPU-Zeit nahe an der Bildzeit => Grafikchip limitiert
    if(gpuMs > cpuMs*1.1f && gpuMs > frameMs*0.6f){ bottleneck="Grafikchip (GPU)"; hint="Renderqualität, Gras oder Texturdetails senken."; }
    else if(cpuMs > frameMs*0.6f || cpuMs > gpuMs){ bottleneck="Prozessor (CPU)"; hint="Sichtweite, Detailstufen-Distanz oder Gras senken."; }
    else { bottleneck="Synchronisation / Wärme"; hint="Gerät evtl. gedrosselt (Hitze) oder FPS-Limit aktiv."; }
}
