// Weer van Open-Meteo (open-meteo.com, CC BY 4.0, geen account nodig). Verstuurt alleen je plaats, afgerond op ongeveer een kilometer.
#include "weer.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <math.h>
#include <time.h>
static const char* sect(const char* j,const char* name){ char k[32]; snprintf(k,32,"\"%s\":{",name); const char* p=strstr(j,k); return p?p+strlen(k):nullptr; }
// leest maximaal n getallen achter "naam": in een blok; geeft het aantal terug
static int nums(const char* s,const char* name,double* o,int n){ if(!s) return 0; const char* end=strchr(s,'}'); char k[40]; snprintf(k,40,"\"%s\":",name); const char* p=strstr(s,k); if(!p||(end&&p>end)) return 0; p+=strlen(k); bool arr=*p=='['; if(arr) p++; int c=0;
  while(c<n){ char* e; double v=strtod(p,&e); if(e==p){ if(strncmp(p,"null",4)) break; v=c?o[c-1]:0; e=(char*)p+4; } o[c++]=v; p=e; if(!arr||*p!=',') break; p++; } return c; }
static uint8_t clampU(double v,int mx){ return v<0?0:v>mx?mx:(uint8_t)(v+.5); }
static int16_t t10(double v){ return (int16_t)lround(v*10); }
bool wxParse(const char* j,Weer& w){
  Weer x; memset(&x,0,sizeof x); double v[24]; const char *c=sect(j,"current"),*m=sect(j,"minutely_15"),*h=sect(j,"hourly"),*d=sect(j,"daily"); if(!c||!h||!d) return false;
  if(nums(c,"temperature_2m",v,1)!=1) return false; x.t=t10(v[0]); if(nums(c,"apparent_temperature",v,1)) x.feel=t10(v[0]); if(nums(c,"weather_code",v,1)) x.code=clampU(v[0],99); if(nums(c,"is_day",v,1)) x.day=v[0]>0; if(nums(c,"relative_humidity_2m",v,1)) x.hum=clampU(v[0],100);
  if(nums(c,"wind_speed_10m",v,1)){ static const uint8_t B[12]={1,6,12,20,29,39,50,62,75,89,103,118}; int b=0; while(b<12&&v[0]>=B[b]) b++; x.bft=b; } if(nums(c,"wind_direction_10m",v,1)) x.dirN=(uint8_t)(((int)(v[0]+22.5)/45)&7);
  tm l; time_t t; if(m&&nums(m,"time",v,1)){ t=(time_t)v[0]; localtime_r(&t,&l); x.rainT0=l.tm_hour*60+l.tm_min; int n=nums(m,"precipitation",v,9); for(int i=0;i<n;i++) x.rain[i]=clampU(v[i]*40,255); }   // mm per kwartier -> tienden van mm per uur
  if(!nums(h,"time",v,1)) return false; t=(time_t)v[0]; localtime_r(&t,&l); x.h0=l.tm_hour; if(nums(h,"temperature_2m",v,24)!=24) return false; for(int i=0;i<24;i++) x.hT[i]=t10(v[i]); int n=nums(h,"precipitation_probability",v,24); for(int i=0;i<n;i++) x.hP[i]=clampU(v[i],100); n=nums(h,"weather_code",v,24); for(int i=0;i<n;i++) x.hC[i]=clampU(v[i],99);
  if(nums(d,"time",v,5)!=5) return false; for(int i=0;i<5;i++){ t=(time_t)v[i]+43200; localtime_r(&t,&l); x.dW[i]=l.tm_wday; } if(nums(d,"temperature_2m_max",v,5)!=5) return false; for(int i=0;i<5;i++) x.dMax[i]=t10(v[i]); if(nums(d,"temperature_2m_min",v,5)!=5) return false; for(int i=0;i<5;i++) x.dMin[i]=t10(v[i]);
  n=nums(d,"weather_code",v,5); for(int i=0;i<n;i++) x.dC[i]=clampU(v[i],99); n=nums(d,"precipitation_probability_max",v,5); for(int i=0;i<n;i++) x.dP[i]=clampU(v[i],100);
  x.at=(uint32_t)time(nullptr); w=x; return true; }
#ifndef HOST_TEST
#include <Arduino.h>
#include <esp_http_client.h>
#include <esp_crt_bundle.h>
bool wxFetch(Weer& w,float lat,float lon){
  static const int MAXB=8192; char* b=(char*)ps_malloc(MAXB); if(!b) return false; bool ok=false;
  char url[620]; snprintf(url,sizeof url,"https://api.open-meteo.com/v1/forecast?latitude=%.2f&longitude=%.2f&current=temperature_2m,apparent_temperature,weather_code,is_day,relative_humidity_2m,wind_speed_10m,wind_direction_10m&minutely_15=precipitation&forecast_minutely_15=9&hourly=temperature_2m,precipitation_probability,weather_code&forecast_hours=24&daily=temperature_2m_max,temperature_2m_min,weather_code,precipitation_probability_max&forecast_days=5&timezone=auto&timeformat=unixtime",lat,lon);
  esp_http_client_config_t c={}; c.url=url; c.timeout_ms=8000; c.crt_bundle_attach=esp_crt_bundle_attach; c.user_agent="StickWatch"; c.buffer_size=2048; c.buffer_size_tx=1024;
  esp_http_client_handle_t h=esp_http_client_init(&c); if(h){ if(esp_http_client_open(h,0)==ESP_OK){ esp_http_client_fetch_headers(h); if(esp_http_client_get_status_code(h)==200){ int n=0; for(;;){ int r=esp_http_client_read(h,b+n,MAXB-1-n); if(r<=0) break; n+=r; if(n>=MAXB-1) break; } b[n]=0; ok=n>200&&wxParse(b,w); } esp_http_client_close(h); } esp_http_client_cleanup(h); }
  free(b); return ok; }
#endif
