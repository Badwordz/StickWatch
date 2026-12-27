// Leest de berichten van Gadgetbridge: bijna-JSON met \x..-tekens en soms atob("..."). Geen hardware, dus op een pc te testen.
#pragma once
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
struct GbOut { char* o; int n, k; void raw(const char* s,int l){ if(k+l<n){ memcpy(o+k,s,l); k+=l; o[k]=0; } }
  void u(uint32_t c){ char b[4]; if(c<0x20) return; if(c<0x80){ b[0]=c; raw(b,1); } else if(c<0x800){ b[0]=0xC0|c>>6; b[1]=0x80|(c&63); raw(b,2); } else if(c<0x10000){ if(c>=0xD800&&c<0xE000) return; b[0]=0xE0|c>>12; b[1]=0x80|(c>>6&63); b[2]=0x80|(c&63); raw(b,3); } } };   // emoji's (boven 0xFFFF) vallen weg
static inline int gbHex(const char* p,int n){ int v=0; for(int i=0;i<n;i++){ char c=p[i]; int d=c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:c>='A'&&c<='F'?c-'A'+10:-1; if(d<0) return -1; v=v*16+d; } return v; }
static inline const char* gbStr(const char* p,GbOut* o){       // p staat op het eerste teken na het aanhalingsteken; geeft de plek na het sluitende teken terug
  while(*p&&*p!='"'){ if(*p!='\\'){ if(o) o->u((uint8_t)*p); p++; continue; } p++; char e=*p; if(!e) return nullptr; p++;
    if(e=='x'){ int v=gbHex(p,2); if(v<0) return nullptr; if(o) o->u(v); p+=2; } else if(e=='u'){ int v=gbHex(p,4); if(v<0) return nullptr; if(o) o->u(v); p+=4; }
    else if(e>='0'&&e<='7'){ int v=e-'0'; for(int i=0;i<2&&*p>='0'&&*p<='7';i++) v=v*8+*p++-'0'; if(o) o->u(v); } else if(e=='n'||e=='t'||e=='r'){ if(o) o->u(' '); } else if(e!='b'&&e!='v'&&e!='f'){ if(o) o->u((uint8_t)e); } }
  return *p=='"'?p+1:nullptr; }
static inline const char* gbSkip(const char* p){               // sla een waarde over, ook geneste
  int d=0; while(*p){ if(*p=='"'){ p=gbStr(p+1,nullptr); if(!p) return nullptr; continue; } if(*p=='{'||*p=='['||*p=='(') d++; else if(*p=='}'||*p==']'||*p==')'){ if(!d) return p; d--; } else if(*p==','&&!d) return p; p++; } return nullptr; }
static inline bool gbGet(const char* s,const char* key,char* out,int n){
  out[0]=0; const char* p=strchr(s,'{'); if(!p) return false; p++; int kl=strlen(key);
  for(;;){ while(*p==' '||*p==',') p++; if(*p!='"') return false; const char* k=p+1; p=gbStr(k,nullptr); if(!p) return false; bool hit=p-1-k==kl&&!memcmp(k,key,kl); while(*p==' ') p++; if(*p++!=':') return false; while(*p==' ') p++;
    if(!hit){ p=gbSkip(p); if(!p) return false; continue; } GbOut o={out,n,0};
    if(*p=='"') return gbStr(p+1,&o)!=nullptr;
    if(!strncmp(p,"atob(\"",6)){ uint32_t v=0; int b=0; for(p+=6;*p&&*p!='"'&&*p!='=';p++){ int d=*p>='A'&&*p<='Z'?*p-'A':*p>='a'&&*p<='z'?*p-'a'+26:*p>='0'&&*p<='9'?*p-'0'+52:*p=='+'?62:*p=='/'?63:-1; if(d<0) return false; v=v<<6|d; b+=6; if(b>=8){ b-=8; o.u(v>>b&255); } } return true; }
    const char* e=gbSkip(p); if(!e) return false; int l=e-p; if(l>=n) l=n-1; memcpy(out,p,l); out[l]=0; return true; } }
static inline long gbInt(const char* s,const char* key,long def){ char b[16]; return gbGet(s,key,b,16)&&(b[0]=='-'||(b[0]>='0'&&b[0]<='9'))?atol(b):def; }
