// Erzeugt Welten aus mehreren Seeds und speichert Übersichtskarten (nur Entwicklung)
#include "world.h"
#include "platform.h"
#include <cstdio>
#include <cstdlib>
int main(int argc,char**argv){
    int size=argc>2?atoi(argv[2]):1536;
    for(int k=1;k<argc&&k<2;k++){}
    uint32_t seeds[4]={(uint32_t)(argc>1?atoi(argv[1]):1),777,4242,90001};
    for(int si=0;si<4;si++){
        World w; w.generate(seeds[si],size);
        int N=512; std::vector<unsigned char> px(N*N*3);
        for(int j=0;j<N;j++) for(int i=0;i<N;i++){
            float x=(i+0.5f)*WORLD_SIZE/N, z=(j+0.5f)*WORLD_SIZE/N; float h=w.height(x,z), wl=w.waterLevel(x,z); int s=w.surface(x,z);
            vec3 c; if(wl>h) c= wl>0.05f? vec3(0.25f,0.45f,0.7f):vec3(0.12f,0.25f,0.38f);
            else { c= s==4?vec3(0.9f,0.9f,0.92f): s==2?vec3(0.5f,0.48f,0.45f): s==3?vec3(0.75f,0.68f,0.5f): s==5?vec3(0.15f,0.15f,0.15f): s==7?vec3(0.5f,0.3f,0.25f): s==6?vec3(0.2f,0.32f,0.15f):vec3(0.4f,0.5f,0.25f);
                   vec3 n=w.normal(x,z); c=c*clampf(0.7f+dot(n,normalize(vec3(-0.5f,0.7f,-0.4f)))*0.45f,0.4f,1.3f); }
            unsigned char*p=&px[(j*N+i)*3]; p[0]=(unsigned char)(clampf(c.x,0,1)*255); p[1]=(unsigned char)(clampf(c.y,0,1)*255); p[2]=(unsigned char)(clampf(c.z,0,1)*255); }
        for(auto&b:w.buildings){ int i=(int)(b.x/WORLD_SIZE*N), j=(int)(b.z/WORLD_SIZE*N); for(int dj=-2;dj<=2;dj++) for(int di=-2;di<=2;di++){ int ii=i+di,jj=j+dj; if(ii>=0&&jj>=0&&ii<N&&jj<N){unsigned char*p=&px[(jj*N+ii)*3]; p[0]=230;p[1]=60;p[2]=40;} } }
        for(auto&f:w.footBridges){ vec3 m=(f.a+f.b)*0.5f; int i=(int)(m.x/WORLD_SIZE*N), j=(int)(m.z/WORLD_SIZE*N); for(int dj=-3;dj<=3;dj++) for(int di=-3;di<=3;di++){ int ii=i+di,jj=j+dj; if(ii>=0&&jj>=0&&ii<N&&jj<N){unsigned char*p=&px[(jj*N+ii)*3]; p[0]=255;p[1]=220;p[2]=0;} } }
        char fn[64]; snprintf(fn,64,"/tmp/map_%u.ppm",seeds[si]); FILE*f=fopen(fn,"wb"); fprintf(f,"P6\n%d %d\n255\n",N,N); fwrite(px.data(),1,px.size(),f); fclose(f);
    }
}
