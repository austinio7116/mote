#include <stdint.h>
#include <string.h>
uint8_t img[0x400000]; static uint32_t nn[0x200000],zz[0x200000]; uint64_t acc[0x200000]; uint64_t total;
void cb(void*u,uint64_t a,uint32_t z,void*d){ uint32_t o=(uint32_t)a-0x10000000; if(o>=0x400000)return; uint32_t i=o>>1; if(zz[i]!=z){ zz[i]=z; uint32_t c=0; for(uint32_t p=0;p<z;){uint16_t h; memcpy(&h,img+o+p,2); p+=(h>>11)>=29?4:2; c++;} nn[i]=c; } total+=nn[i]; acc[i]+=nn[i]; }
