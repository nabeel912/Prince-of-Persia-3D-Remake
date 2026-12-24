// headless.cpp: runs the core without a window, for tests. script: "frame:key,frame:key-,..."; dumps ppm frames, wav and timing
#include "core_api.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <string>
#include <vector>
#include <map>
#include <time.h>
#include <unistd.h>
extern unsigned char* MemBase; static retro_keyboard_callback kb; static std::map<std::string,std::string> opt; static double sfps=70, srate=48000; static bool quit_;
static std::vector<int16_t> wav; static std::vector<uint32_t> last; static unsigned W,H; static int frame_, uniq; static bool dbg;
static double now(){ timespec t; clock_gettime(CLOCK_MONOTONIC,&t); return t.tv_sec*1e3+t.tv_nsec/1e6; }
static void RETRO_CALLCONV lg(retro_log_level l,const char*f,...){ if(!dbg&&l<RETRO_LOG_WARN) return; va_list a; va_start(a,f); vfprintf(stderr,f,a); va_end(a); if(f[0]&&f[strlen(f)-1]!='\n') fputc('\n',stderr); }
static bool RETRO_CALLCONV env(unsigned c,void*d){ switch(c){
 case RETRO_ENVIRONMENT_GET_LOG_INTERFACE: ((retro_log_callback*)d)->log=lg; return true;
 case RETRO_ENVIRONMENT_SET_KEYBOARD_CALLBACK: kb=*(retro_keyboard_callback*)d; return true;
 case RETRO_ENVIRONMENT_SET_PIXEL_FORMAT: return true;
 case RETRO_ENVIRONMENT_GET_SYSTEM_DIRECTORY: case RETRO_ENVIRONMENT_GET_SAVE_DIRECTORY: *(const char**)d="/tmp"; return true;
 case RETRO_ENVIRONMENT_GET_VARIABLE: { auto*v=(retro_variable*)d; auto i=opt.find(v->key); v->value=i==opt.end()?NULL:i->second.c_str(); return v->value!=NULL; }
 case RETRO_ENVIRONMENT_SET_SYSTEM_AV_INFO: sfps=((retro_system_av_info*)d)->timing.fps; return true;
 case RETRO_ENVIRONMENT_SHUTDOWN: quit_=true; return true;
 case RETRO_ENVIRONMENT_SET_MESSAGE_EXT: fprintf(stderr,"[msg] %s\n",((retro_message_ext*)d)->msg); return true;
 case RETRO_ENVIRONMENT_GET_VARIABLE_UPDATE: *(bool*)d=false; return true; }
 return false; }
static void RETRO_CALLCONV vid(const void*p,unsigned w,unsigned h,size_t pitch){ if(!p) return; size_t n=w*h; if(w!=W||h!=H||last.size()!=n||memcmp(last.data(),p,n*4)) uniq++; W=w;H=h; last.assign((uint32_t*)p,(uint32_t*)p+n); }
static size_t RETRO_CALLCONV aud(const int16_t*d,size_t n){ wav.insert(wav.end(),d,d+n*2); return n; }
static void RETRO_CALLCONV poll(){} static bool held[512]; static int16_t RETRO_CALLCONV inp(unsigned p,unsigned d,unsigned,unsigned id){ return !p&&d==RETRO_DEVICE_KEYBOARD&&id<512&&held[id]; }
static void ppm(const char*fn){ FILE*f=fopen(fn,"wb"); fprintf(f,"P6 %u %u 255\n",W,H); for(uint32_t c:last){ unsigned char b[3]={(unsigned char)(c>>16),(unsigned char)(c>>8),(unsigned char)c}; fwrite(b,3,1,f);} fclose(f); }
int main(int ac,char**av){ // headless game frames outprefix script shots(every N or list) [k=v...]
 const char*game=av[1]; int N=atoi(av[2]); std::string out=av[3]; std::multimap<int,std::string> ev; std::map<int,bool> shot; 
 for(char*t=strtok(av[4],",");t;t=strtok(0,",")){ char*c=strchr(t,':'); if(c) ev.insert({atoi(t),c+1}); }
 for(char*t=strtok(av[5],",");t;t=strtok(0,",")) shot[atoi(t)]=true;
 for(int i=6;i<ac;i++){ char*e=strchr(av[i],'='); if(!e){dbg=true;continue;} opt[std::string(av[i],e)]=e+1; }
 retro_set_environment(env); retro_set_video_refresh(vid); retro_set_audio_sample_batch(aud); retro_set_input_poll(poll); retro_set_input_state(inp); retro_init();
 retro_game_info gi={game}; if(!retro_load_game(&gi)) return 1; retro_system_av_info ai; retro_get_system_av_info(&ai); sfps=ai.timing.fps; srate=ai.timing.sample_rate;
 std::map<int,int> up; double t0=now(),mx=0; int slow=0; double lt=t0; int u0=0; FILE*log=fopen((out+"_hash.txt").c_str(),"w");
 for(int f=0;f<N&&!quit_;f++){ frame_=f; auto r=ev.equal_range(f); for(auto i=r.first;i!=r.second;++i){ std::string s=i->second; int hold=6; size_t x=s.find('x'); int k; if(x!=std::string::npos){hold=atoi(s.c_str()+x+1);} k=atoi(s.c_str()); held[k]=true; kb.callback(true,k,0,0); up[k]=f+hold; }
  for(auto i=up.begin();i!=up.end();) if(i->second<=f){ held[i->first]=false; kb.callback(false,i->first,0,0); i=up.erase(i);} else ++i;
  int u=uniq; double a=now(); retro_run(); double b=now()-a; if(f>60){ if(b>mx) mx=b; if(b>1000/sfps) slow++; } fputc(uniq!=u?'1':'0',log); { static FILE*md=getenv("MEMD")?fopen(getenv("MEMD"),"wb"):0; static int m0=getenv("M0")?atoi(getenv("M0")):0,mn=getenv("MN")?atoi(getenv("MN")):1; if(md&&f>=m0&&(f-m0)%mn==0) fwrite(MemBase+(getenv("MBS")?atoi(getenv("MBS")):0),1,getenv("MSZ")?atoi(getenv("MSZ")):655360,md); } if(shot.count(f)){ char n[300]; snprintf(n,300,"%s_%05d.ppm",out.c_str(),f); ppm(n);} 
  static double sched=0; if(!getenv("FAST")){ if(!sched) sched=now(); sched+=1000/sfps; double w=sched-now(); if(w>0){ timespec q={0,(long)(w*1e6)}; nanosleep(&q,0);} else if(w<-50) sched=now(); } }
 fclose(log); printf("frames %d %ux%u @%.2f  unique %d  wall %.1fs  slowest frame %.1f ms  over-budget %d  audio %.2fs\n",frame_+1,W,H,sfps,uniq,(now()-t0)/1e3,mx,slow,wav.size()/2/srate);
 FILE*f=fopen((out+".wav").c_str(),"wb"); uint32_t dl=wav.size()*2; struct{char r[4];uint32_t s;char w[8];uint32_t fs;uint16_t t,c;uint32_t sr,br;uint16_t ba,bp;char d[4];uint32_t dl;} __attribute__((packed)) h={{'R','I','F','F'},36+dl,{'W','A','V','E','f','m','t',' '},16,1,2,(uint32_t)srate,(uint32_t)srate*4,4,16,{'d','a','t','a'},dl}; fwrite(&h,44,1,f); fwrite(wav.data(),1,dl,f); fclose(f); fflush(0); _exit(0); }
