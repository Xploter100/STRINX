#include "Core.h"
#include "Fx.h"
#include "InstrumentData.h"
#include <chrono>
#include <cstdio>
#include <cstring>
#include <fstream>
using namespace sx;
static bool readWav(const char* path, std::vector<float>& L, std::vector<float>& R, double& sr)
{
  std::ifstream f(path,std::ios::binary); if(!f) return false; char id[4]; uint32_t sz; f.read(id,4); f.read((char*)&sz,4); char w[4]; f.read(w,4);
  int ch=2; while(f.read(id,4)){ f.read((char*)&sz,4);
    if(!memcmp(id,"fmt ",4)){ uint16_t a,c; uint32_t s; f.read((char*)&a,2); f.read((char*)&c,2); f.read((char*)&s,4); ch=c; sr=s; f.seekg(sz-8,std::ios::cur);}
    else if(!memcmp(id,"data",4)){ size_t n=sz/(4*ch); std::vector<float> raw(n*ch); f.read((char*)raw.data(),sz); L.resize(n); R.resize(n); for(size_t i=0;i<n;++i){ L[i]=raw[i*ch]; R[i]=raw[i*ch+(ch>1)]; } return true; }
    else f.seekg(sz+(sz&1),std::ios::cur); } return false; }
static std::array<Instrument,3> inst;
static void loadAll(){
  for(int k=0;k<3;++k){ const InstMeta& im=kInstMeta[k]; inst[k].lowest=im.lowest; inst[k].highest=im.highest;
    for(int s=0;s<4;++s){ const ZoneMeta& zm=im.z[s]; std::string fn=std::string("wav/")+std::string(zm.resource).substr(0,std::string(zm.resource).size()-5)+".wav"; std::vector<float> L,R; double sr; if(!readWav(fn.c_str(),L,R,sr)){ printf("NO LEE %s\n",fn.c_str()); exit(1);} 
      Zone& z=inst[k].zone[s]; z.setData(L.data(),R.data(),(int)L.size()); z.sr=zm.sr; z.f0=zm.f0; z.midi=zm.midi; z.loopStart=zm.loopStart; z.loopEnd=zm.loopEnd; z.xfade=zm.xfade; z.rise=zm.rise; z.rho=zm.rho; if(z.loopEnd>=z.length) z.loopEnd=z.length-1; } } }
static double yin(const float* x,int n,double sr,double fmin,double fmax){
  int tmin=(int)(sr/fmax), tmax=(int)(sr/fmin); std::vector<double> d(tmax+1,0), c(tmax+1,1); int m=n-tmax; for(int t=1;t<=tmax;++t){ double s=0; for(int i=0;i<m;++i){ double df=x[i]-x[i+t]; s+=df*df;} d[t]=s;} double cum=0; for(int t=1;t<=tmax;++t){ cum+=d[t]; c[t]=d[t]*t/std::max(cum,1e-12);} 
  for(int t=tmin;t<tmax;++t) if(c[t]<0.15){ while(t+1<tmax&&c[t+1]<c[t]) ++t; double a=c[t-1],b=c[t],cc=c[t+1],den=a-2*b+cc,off=den!=0?0.5*(a-cc)/den:0; return sr/(t+off);} return 0; }
static void renderNote(Engine& e,int note,float vel,double sec,double sr,const Params& p,std::vector<float>& L,std::vector<float>& R,double holdSec){
  size_t n=(size_t)(sec*sr); L.assign(n,0); R.assign(n,0); e.noteOn(note,vel,p); size_t offAt=(size_t)(holdSec*sr), pos=0; const size_t B=256;
  while(pos<n){ size_t k=std::min(B,n-pos); if(pos<=offAt&&pos+k>offAt){ e.render(&L[pos],&R[pos],(int)(offAt-pos),p); e.noteOff(note); size_t r=pos+(offAt-pos); e.render(&L[r],&R[r],(int)(pos+k-r),p);} else e.render(&L[pos],&R[pos],(int)k,p); pos+=k; } }
int main(){
  loadAll(); const double SR=48000; Engine e; e.prepare(SR); Params p; p.art=artSustain; p.vibDepth=0; p.attackMs=40;
  printf("=== 1) AFINACION en todo el rango (YIN sobre 0.5 s de sostenido; error en cents contra temperamento igual) ===\n");
  const char* names[3]={"violin","viola","cello"};
  for(int k=0;k<3;++k){ e.setInstrument(&inst[k]); for(int blend=1;blend>=0;--blend){ p.blend=blend; double worst=0,sum=0; int cnt=0; double worstAt=0;
      for(int note=inst[k].lowest; note<=inst[k].highest; note+=1){ std::vector<float> L,R; e.allSoundOff(); renderNote(e,note,0.8f,1.6,SR,p,L,R,1.6);
        std::vector<float> m(L.size()); for(size_t i=0;i<m.size();++i) m[i]=0.5f*(L[i]+R[i]);
        double f0=440*std::pow(2.0,(note-69)/12.0); double f=yin(&m[(size_t)(0.9*SR)],(int)(0.4*SR),SR,f0*0.7,f0*1.4); if(f<=0) continue; double cents=1200*std::log2(f/f0); sum+=std::fabs(cents); ++cnt; if(std::fabs(cents)>worst){worst=std::fabs(cents); worstAt=note;} }
      printf("  %-6s blend=%d: %d notas | error medio %.1f cents | peor %.1f cents (nota MIDI %.0f)\n",names[k],blend,cnt,sum/cnt,worst,worstAt); } }
  printf("\n=== 2) SOSTENIDO LARGO (12 s) ===\n");
  for(int k=0;k<3;++k){ e.setInstrument(&inst[k]); e.allSoundOff(); Params q=p; q.art=artVibrato; q.attackMs=180; int note=inst[k].zone[1].midi+3; std::vector<float> L,R; renderNote(e,note,0.8f,12,SR,q,L,R,12);
    double mn=1e9,mx=-1e9,pk=0; bool bad=false; for(size_t i=0;i<L.size();++i){ if(!std::isfinite(L[i])) bad=true; pk=std::max(pk,(double)std::fabs(L[i])); }
    for(size_t i=(size_t)(2*SR);i+(size_t)(0.1*SR)<L.size();i+=(size_t)(0.1*SR)){ double s=0; for(size_t j=0;j<(size_t)(0.1*SR);++j) s+=L[i+j]*L[i+j]; double db=10*std::log10(s/(0.1*SR)+1e-12); mn=std::min(mn,db); mx=std::max(mx,db);} 
    printf("  %-6s nota %d: variacion de nivel entre 2 y 12 s = %.1f dB | pico %.2f | NaN: %s\n",names[k],note,mx-mn,pk,bad?"SI":"no"); }
  printf("\n=== 3) CPU: 16 voces simultaneas + cadena de efectos completa, 10 s ===\n");
  { e.setInstrument(&inst[0]); e.allSoundOff(); Params q=p; q.art=artVibrato; q.rvMix=0.4f; q.chMix=0.5f; q.dlMix=0.4f; q.lfWear=0.4f; q.lfDirt=0.3f; q.lfCab=0.3f; FxChain fx; fx.prepare(SR);
    for(int i=0;i<16;++i) e.noteOn(58+i*2,0.8f,q); size_t n=(size_t)(10*SR); std::vector<float> L(256),R(256); auto t0=std::chrono::steady_clock::now(); double pk=0; bool bad=false;
    for(size_t pos=0;pos<n;pos+=256){ std::fill(L.begin(),L.end(),0.f); std::fill(R.begin(),R.end(),0.f); e.render(L.data(),R.data(),256,q); fx.process(L.data(),R.data(),256,q); for(int i=0;i<256;++i){ pk=std::max(pk,(double)std::max(std::fabs(L[i]),std::fabs(R[i]))); if(!std::isfinite(L[i])) bad=true; } }
    double sec=std::chrono::duration<double>(std::chrono::steady_clock::now()-t0).count(); printf("  16 voces + efectos: %.2f s de calculo para 10 s de audio = %.1f%% de un nucleo | pico de salida %.2f (limitador) | NaN: %s | memoria de muestras: %.1f MB (los 3 instrumentos)\n",sec,sec/10*100,pk,bad?"SI":"no",(3*4*(double)inst[0].zone[0].L.size()*8/1e6)); }
  printf("\n=== 4) EFECTOS: cola del reverb y estabilidad ===\n");
  { FxChain fx; fx.prepare(SR); Params q; q.rvMix=1.f; q.rvSize=0.9f; q.chMix=0; q.dlMix=0; std::vector<float> L((size_t)(12*SR),0.f),R=L; L[100]=1.f; R[100]=1.f; fx.process(L.data(),R.data(),(int)L.size(),q);
    auto lvl=[&](double t){ size_t i=(size_t)(t*SR); double s=0; for(size_t j=0;j<(size_t)(0.05*SR);++j) s+=L[i+j]*L[i+j]; return 10*std::log10(s/(0.05*SR)+1e-18); };
    printf("  impulso -> nivel a 0.5 s: %.1f dB | 2 s: %.1f dB | 5 s: %.1f dB | 10 s: %.1f dB (debe bajar siempre)\n",lvl(0.5),lvl(2),lvl(5),lvl(10));
    FxChain fx2; fx2.prepare(SR); Params q2; q2.dlMix=1.f; q2.dlFdbk=1.f; q2.dlTime=0.2f; q2.rvMix=0; std::vector<float> A((size_t)(20*SR),0.f),B=A; A[100]=1; B[100]=1; fx2.process(A.data(),B.data(),(int)A.size(),q2); double pk=0; bool bad=false; for(float v:A){ pk=std::max(pk,(double)std::fabs(v)); if(!std::isfinite(v)) bad=true; }
    printf("  delay con feedback al maximo, 20 s: pico %.2f, NaN: %s (no debe crecer)\n",pk,bad?"SI":"no"); }
  return 0; }
