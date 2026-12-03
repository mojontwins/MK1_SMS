// smsshot: headless Gearsystem harness. Runs a ROM for N frames, optionally
// pressing keys on given frames, and writes PPM screenshots + a RAM dump.
// usage: smsshot rom.sms frames out_prefix [shot_frame ...] [--hold key@from-to ...]
//        [--trace A-B file]  (hex RAM range A..B written every frame)
//        [--vwatch A-B file]  (with --sync: VRAM A..B each time it changes, with the PC after the change)
//        [--watch PC A-B file]  (with --sync: RAM range A..B each time the CPU reaches PC)
//        (writes prefix_ram.bin and prefix_vram.bin at the end)
//        [--sync PC]  (hex: frames are game frames, counted each time the CPU reaches PC)
//        [--pcs file]  (PC and SP at the end of every frame: where a hung game is)
//        [--satlog file]  (the visible sprite list in VRAM at the end of every frame, or every game frame with --sync: n, then y,x,tile each)
//        [--hist F file]  (with --sync: cycles per PC from game frame F on, for profiling)
//        [--poke ADDR=VAL@frame ...]  (hex ADDR and VAL: write RAM before that frame, for tests)
#include "gearsystem.h"
#include "Profiler.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#include <string>
struct Hold { GS_Keys k; int a, b; bool pause; };
static GS_Keys keyOf(const char* s){
  if(!strcmp(s,"up"))return Key_Up; if(!strcmp(s,"down"))return Key_Down; if(!strcmp(s,"left"))return Key_Left;
  if(!strcmp(s,"right"))return Key_Right; if(!strcmp(s,"1"))return Key_1; if(!strcmp(s,"2"))return Key_2; return Key_Start; }
int main(int argc,char**argv){
  if(argc<4){fprintf(stderr,"usage\n");return 1;}
  GearsystemCore* core=new GearsystemCore(); core->Init(GS_PIXEL_RGBA8888);
  // --pal: a PAL console (50 Hz); anywhere among the options
  bool pal=false; for(int i=4;i<argc;i++) if(!strcmp(argv[i],"--pal")) pal=true;
  Cartridge::ForceConfiguration fc; fc.type=Cartridge::CartridgeSegaMapper; fc.zone=Cartridge::CartridgeExportSMS;
  fc.region=Cartridge::CartridgePAL; fc.system=Cartridge::CartridgeSMS;
  if(!core->LoadROM(argv[1], pal ? &fc : NULL)){fprintf(stderr,"load failed\n");return 1;}
  int frames=atoi(argv[2]); std::string pre=argv[3];
  std::vector<int> shots; std::vector<Hold> holds; struct Poke{unsigned a,v; int f;}; std::vector<Poke> pokes; struct Fill{unsigned a,b,v; int f0,f1;}; std::vector<Fill> fills; int profFrom=-1, profTo=-1; std::string profOut; unsigned trA=0,trB=0; std::string trOut; FILE*trF=0; int syncPC=-1; int watchPC=-1; u16 prevPC=0; int mwA=-1; int mwLast=-1; FILE*mwF=0; unsigned vwA=0,vwB=0; FILE*vwF=0; std::vector<u8> vwLast; unsigned wA=0,wB=0; FILE*wF=0; FILE*pcF=0; FILE*satF=0; int histFrom=-1; std::string histOut; std::vector<unsigned long long> hist(65536,0);
  for(int i=4;i<argc;i++){ if(!strcmp(argv[i],"--profile")&&i+2<argc){ sscanf(argv[++i],"%d-%d",&profFrom,&profTo); profOut=argv[++i]; continue; }
    if(!strcmp(argv[i],"--vwatch")&&i+2<argc){ sscanf(argv[++i],"%x-%x",&vwA,&vwB); vwF=fopen(argv[++i],"w"); continue; }
    if(!strcmp(argv[i],"--mwatch")&&i+2<argc){ sscanf(argv[++i],"%x",&mwA); mwF=fopen(argv[++i],"w"); continue; }
    if(!strcmp(argv[i],"--watch")&&i+3<argc){ sscanf(argv[++i],"%x",&watchPC); sscanf(argv[++i],"%x-%x",&wA,&wB); wF=fopen(argv[++i],"w"); continue; }
    if(!strcmp(argv[i],"--pcs")&&i+1<argc){ pcF=fopen(argv[++i],"w"); continue; }
    if(!strcmp(argv[i],"--satlog")&&i+1<argc){ satF=fopen(argv[++i],"w"); continue; }
    if(!strcmp(argv[i],"--hist")&&i+2<argc){ histFrom=atoi(argv[++i]); histOut=argv[++i]; continue; }
    if(!strcmp(argv[i],"--sync")&&i+1<argc){ sscanf(argv[++i],"%x",&syncPC); continue; }
    if(!strcmp(argv[i],"--trace")&&i+2<argc){ sscanf(argv[++i],"%x-%x",&trA,&trB); trOut=argv[++i]; continue; }
    if(!strcmp(argv[i],"--pal")) continue;
    if(!strcmp(argv[i],"--fill")&&i+1<argc){ Fill q; sscanf(argv[++i],"%x-%x=%x@%d-%d",&q.a,&q.b,&q.v,&q.f0,&q.f1); fills.push_back(q); continue; }
    if(!strcmp(argv[i],"--poke")&&i+1<argc){ Poke p; sscanf(argv[++i],"%x=%x@%d",&p.a,&p.v,&p.f); pokes.push_back(p); continue; }
    if(!strcmp(argv[i],"--hold")&&i+1<argc){ char k[16]; int a,b; sscanf(argv[++i],"%15[^@]@%d-%d",k,&a,&b);
      holds.push_back({keyOf(k),a,b,!strcmp(k,"pause")}); } else shots.push_back(atoi(argv[i])); }
  std::vector<u8> fb(GS_RESOLUTION_MAX_WIDTH_WITH_OVERSCAN*GS_RESOLUTION_MAX_HEIGHT_WITH_OVERSCAN*4);
  static s16 snd[GS_AUDIO_BUFFER_SIZE]; int sc=0; long long audioEnergy=0;
  if(!trOut.empty()) trF=fopen(trOut.c_str(),"w");
  if(syncPC>=0){
    // Game-frame mode: a "frame" is one pass through the game loop, marked by
    // the CPU reaching syncPC (e.g. _pad_poll). Holds, pokes, shots and the
    // trace use game frames, so a build that lags (or not) on some frame sees
    // the same input on the same game frame.
    static s16 snd2[GS_AUDIO_BUFFER_SIZE]; int sc2=0; int f=0; long vb=0; int shotPending=0;
    Processor* cpu=core->GetProcessor();
    while(f<frames && vb<(long)frames*40){
      u16 pcBefore=cpu->GetState()->PC->GetValue();
      unsigned int cyc; bool v=core->RunCycle(fb.data(),cyc,true);
      if(histFrom>=0 && f>=histFrom) hist[pcBefore]+=cyc;
      if(v){ core->EndFrame(snd2,&sc2); ++vb;
        if(shotPending){ core->RenderFrameBuffer(fb.data()); GS_RuntimeInfo ri; core->GetRuntimeInfo(ri);
          char fn[512]; snprintf(fn,sizeof fn,"%s_f%04d.ppm",pre.c_str(),shotPending); FILE*o=fopen(fn,"wb");
          fprintf(o,"P6\n%d %d\n255\n",ri.screen_width,ri.screen_height); for(int q=0;q<ri.screen_width*ri.screen_height;q++) fwrite(&fb[q*4],1,3,o); fclose(o); shotPending=0; } }
      if(vwF){ u8*vr=core->GetVideo()->GetVRAM(); if(vwLast.empty()) vwLast.assign(vr+vwA,vr+vwB+1);
        else if(memcmp(vwLast.data(),vr+vwA,vwB-vwA+1)){ fprintf(vwF,"%d %04X ",f,cpu->GetState()->PC->GetValue()); for(unsigned a=vwA;a<=vwB;a++) fprintf(vwF,"%02x",vr[a]); fputc(10,vwF); vwLast.assign(vr+vwA,vr+vwB+1);} }
      if(wF && cpu->GetState()->PC->GetValue()==(u16)watchPC){ u16 sp=cpu->GetState()->SP->GetValue(); fprintf(wF,"%d prev=%04X sp=%04X ret=%02X%02X ",f,prevPC,sp,core->GetMemory()->Retrieve(sp+1),core->GetMemory()->Retrieve(sp)); for(unsigned a=wA;a<=wB;a++) fprintf(wF,"%02x",core->GetMemory()->Retrieve((u16)a)); fputc(10,wF); }
      if(mwF){ int v=core->GetMemory()->Retrieve((u16)mwA); if(v!=mwLast){ if(mwLast>=0) fprintf(mwF,"%d pc=%04X prev=%04X %02X->%02X\n",f,cpu->GetState()->PC->GetValue(),prevPC,mwLast,v); mwLast=v; } }
      prevPC=cpu->GetState()->PC->GetValue();
      if(cpu->GetState()->PC->GetValue()!=(u16)syncPC) continue;
      ++f;
      for(auto&h:holds){ if(f==h.a){ if(h.pause) core->KeyPressed(Joypad_1,Key_Start); else core->KeyPressed(Joypad_1,h.k);}
                         if(f==h.b+1){ if(h.pause) core->KeyReleased(Joypad_1,Key_Start); else core->KeyReleased(Joypad_1,h.k);} }
      for(auto&p:pokes) if(f==p.f) core->GetMemory()->Write((u16)p.a,(u8)p.v);
      for(auto&q:fills) if(f>=q.f0&&f<=q.f1) for(unsigned a=q.a;a<=q.b;a++) core->GetMemory()->Write((u16)a,(u8)q.v);
      if(trF){ fprintf(trF,"%d ",f); for(unsigned a=trA;a<=trB;a++) fprintf(trF,"%02x",core->GetMemory()->Retrieve((u16)a)); fputc(10,trF); }
      if(satF){ u8*vr=core->GetVideo()->GetVRAM(); int n=0; while(n<64 && vr[0x3F00+n]!=0xD0) n++;
        fprintf(satF,"%d %d",f,n); for(int k=0;k<n;k++) fprintf(satF," %d,%d,%d",vr[0x3F00+k],vr[0x3F80+2*k],vr[0x3F81+2*k]); fputc(10,satF); }
      for(int sh:shots) if(sh==f) shotPending=f;   // written at the next vblank, when the frame is complete
      unsigned int c2; if(core->RunCycle(fb.data(),c2,true)){ core->EndFrame(snd2,&sc2); ++vb; }   // step off syncPC
    }
    if(trF) fclose(trF);
    if(histFrom>=0){ FILE*o=fopen(histOut.c_str(),"w"); for(int a=0;a<65536;a++) if(hist[a]) fprintf(o,"%04X %llu\n",a,hist[a]); fclose(o); }
    std::string rf=pre+"_ram.bin"; FILE*r=fopen(rf.c_str(),"wb");
    for(int a=0xC000;a<0xE000;a++){ u8 v=core->GetMemory()->Retrieve(a); fwrite(&v,1,1,r);} fclose(r); { std::string vf=pre+"_vram.bin"; FILE*vv=fopen(vf.c_str(),"wb"); fwrite(core->GetVideo()->GetVRAM(),1,0x4000,vv); fclose(vv); }
    printf("game frames %d, video frames %ld\n",f,vb);
    return 0;
  }
  for(int f=1;f<=frames;f++){
    for(auto&h:holds){ if(f==h.a){ if(h.pause) core->KeyPressed(Joypad_1,Key_Start); else core->KeyPressed(Joypad_1,h.k);} 
                       if(f==h.b+1){ if(h.pause) core->KeyReleased(Joypad_1,Key_Start); else core->KeyReleased(Joypad_1,h.k);} }
    for(auto&p:pokes) if(f==p.f) core->GetMemory()->Write((u16)p.a,(u8)p.v);
    if(f==profFrom){ core->GetProfiler()->Reset(); core->GetProfiler()->Enable(true); }
    core->RunToVBlank(fb.data(),snd,&sc);
    if(f==profTo){ Profiler* pr=core->GetProfiler(); pr->Sync(); FILE*o=fopen(profOut.c_str(),"w");
      std::vector<const GS_Profiler_Function*> v; for(u32 i=0;i<pr->GetFunctionCount();i++) v.push_back(&pr->GetFunctions()[i]);
      std::sort(v.begin(),v.end(),[](auto a,auto b){return a->inclusive_cycles>b->inclusive_cycles;});
      fprintf(o,"# frames %d-%d, total cycles %llu (%.1f frames @ 59736 cycles/frame NTSC)\n# addr bank calls inclusive exclusive min max\n",
        profFrom,profTo,(unsigned long long)pr->GetTotalCycles(),pr->GetTotalCycles()/59736.0);
      for(auto fn:v) fprintf(o,"%04X %u %u %llu %llu %u %u\n",fn->address,fn->bank,fn->calls,(unsigned long long)fn->inclusive_cycles,(unsigned long long)fn->exclusive_cycles,fn->min_cycles,fn->max_cycles);
      fclose(o); pr->Enable(false); printf("profile %s\n",profOut.c_str()); }
    if(satF){ u8*vr=core->GetVideo()->GetVRAM(); int n=0; while(n<64 && vr[0x3F00+n]!=0xD0) n++;
      fprintf(satF,"%d %d",f,n); for(int k=0;k<n;k++) fprintf(satF," %d,%d,%d",vr[0x3F00+k],vr[0x3F80+2*k],vr[0x3F81+2*k]); fputc(10,satF); }
    if(pcF){ Processor* cp=core->GetProcessor(); fprintf(pcF,"%d %04X %04X\n",f,cp->GetState()->PC->GetValue(),cp->GetState()->SP->GetValue()); }
    if(trF){ fprintf(trF,"%d ",f); for(unsigned a=trA;a<=trB;a++) fprintf(trF,"%02x",core->GetMemory()->Retrieve((u16)a)); fputc(10,trF); }
    for(int i=0;i<sc;i++) audioEnergy+= (long long)snd[i]*snd[i]/1024;
    for(int s:shots) if(s==f){ GS_RuntimeInfo ri; core->GetRuntimeInfo(ri);
      char fn[512]; snprintf(fn,sizeof fn,"%s_f%04d.ppm",pre.c_str(),f); FILE*o=fopen(fn,"wb");
      fprintf(o,"P6\n%d %d\n255\n",ri.screen_width,ri.screen_height); for(int p=0;p<ri.screen_width*ri.screen_height;p++) fwrite(&fb[p*4],1,3,o); fclose(o);
      printf("shot %s (%dx%d)\n",fn,ri.screen_width,ri.screen_height); }
  }
  // dump work RAM C000-DFFF
  std::string rf=pre+"_ram.bin"; FILE*r=fopen(rf.c_str(),"wb");
  for(int a=0xC000;a<0xE000;a++){ u8 v=core->GetMemory()->Retrieve(a); fwrite(&v,1,1,r);} fclose(r); { std::string vf=pre+"_vram.bin"; FILE*vv=fopen(vf.c_str(),"wb"); fwrite(core->GetVideo()->GetVRAM(),1,0x4000,vv); fclose(vv); }
  if(trF) fclose(trF);
  printf("audio_energy %lld\n",audioEnergy);
  return 0; }
bool g_mcp_stdio_mode = false;
