/* Marks given by the ORIGINAL D600 algorithm: d600ref LUMA.raw BASE KB(99=auto) OUT. Reference for PeakingTest. GPL-3.0-or-later */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef unsigned int u32; typedef unsigned char u8; typedef unsigned short u16;
#include PEAK_H_D600   /* the original peak.h of the D600 */
static u8 Y[640*484], C1[320*240], C2[320*240]; static u32 clk; static pk_state s;
int main(int c,char**v){ FILE*f=fopen(v[1],"rb"); fread(Y,1,307200,f); fclose(f); u32 base=atoi(v[2]), kb=atoi(v[3]);

 static u8 o[640*484]; memcpy(o,Y,sizeof o);
 pk_init(&s,base); s.kauto=kb==99; s.kb=kb==99?10:kb; s.kbe=s.kb;
 for(int r=0;r<4;r++){ for(int k=0;k<8;k++) s.kb?pk_slice_b(&s,Y,k):pk_slice(&s,Y,k); if(r==3)break;
  u32 half=s.hcount>>1,acc=0,med=0; for(med=0;med<63;med++){acc+=pk_hist[med]; if(acc>half)break;} s.med=med; s.T=base+2*med; memset(pk_hist,0,sizeof pk_hist); if(s.kb)pk_bins(&s); s.hcount=0; }
 u32 n=0; f=fopen(v[4],"wb"); for(int k=0;k<8;k++){ n+=s.n[k]; for(u32 i=0;i<s.n[k];i++) fwrite(&pk_list[k][i],4,1,f);} fclose(f);
 printf("base %u B %u: marks %u, median %u, T %u, zones",base,s.kbe,n,s.med,s.T); for(int b=0;b<8;b++) printf(" %u",s.Tbin[b]); printf(", overflow %u\n",s.overflow); }
