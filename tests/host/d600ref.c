/* Marks given by the ORIGINAL D600 algorithm, and what the D700 paints: d600ref LUMA.raw BASE KB(99=auto) OUT. OUT = marks; OUT.p = painted.
   With noise it adds the rules of the D700 (see resident.c), written here in the plainest way. Reference for PeakingTest. GPL-3.0-or-later */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef unsigned int u32; typedef unsigned char u8; typedef unsigned short u16;
#include PEAK_H_D600   /* the original peak.h of the D600 */
static u8 Y[640*484], C1[320*240], C2[320*240]; static u32 clk; static pk_state s; static int low; static u8 M[242][322];
static double quart(int b,u32*n){ u32 c=0,a=0,i=0; for(int k=0;k<PK_HB;k++) c+=pk_bhist[b][k]; *n=c; if(!c) return 0; while(i<PK_HB-1&&(a+pk_bhist[b][i])*4<c) a+=pk_bhist[b][i++]; u32 ci=pk_bhist[b][i]?pk_bhist[b][i]:1; int q=(int)i*100+(int)((c-a*4)*100/(ci*4))-50; return q>0?q:0; }
static void rules(u32 med){ u32 n[8]; int q[8]; int fl=9999; for(int b=0;b<8;b++){ q[b]=quart(b,n+b); if(b>=1&&b<=4&&n[b]>=PK_MINB&&q[b]<fl) fl=q[b]; }
 u32 keep=s.kb,ka=s.kauto,k=s.kb; low=0; if(ka){ k=med<=1?10:med==2?20:med<5?30:med<9?20:25; if(med<5){ if(fl>=181) k=30; else if(fl>=119&&k<20) k=20; } } if(k){ if(fl>=119) low=2; if(med>=5) low=3; }
 u32 few[8]; for(int b=0;b<8;b++) few[b]=n[b]<PK_MINB; s.kauto=0; s.kb=k; pk_bins(&s); s.kauto=ka; s.kb=keep; if(!low) return;
 u32 T[8]; for(int b=0;b<8;b++){ T[b]=s.Tbin[b]; if(few[b]){ for(int i=b-1;i>=0;i--) if(!few[i]){ if(s.Tbin[i]>T[b]) T[b]=s.Tbin[i]; break; } for(int i=b+1;i<8;i++) if(!few[i]){ if(s.Tbin[i]>T[b]) T[b]=s.Tbin[i]; break; } } if(T[b]>255) T[b]=255; }
 for(int i=0;i<256;i++) s.Tb[i]=T[i>>5]; if(T[1]>T[0]) for(int i=0;i<32;i++) s.Tb[i]=T[0]+((T[1]-T[0])*(i<24?i+8:32))/32; }
int main(int c,char**v){ FILE*f=fopen(v[1],"rb"); fread(Y,1,307200,f); fclose(f); u32 base=atoi(v[2]), kb=atoi(v[3]);

 static u8 o[640*484]; memcpy(o,Y,sizeof o);
 pk_init(&s,base); s.kauto=kb==99; s.kb=kb==99?10:kb; s.kbe=s.kb;
 for(int r=0;r<4;r++){ for(int k=0;k<8;k++) s.kb?pk_slice_b(&s,Y,k):pk_slice(&s,Y,k); if(r==3)break;
  u32 half=s.hcount>>1,acc=0,med=0; for(med=0;med<63;med++){acc+=pk_hist[med]; if(acc>half)break;} s.med=med; s.T=base+2*med; memset(pk_hist,0,sizeof pk_hist); if(s.kb||s.kauto) rules(med); s.hcount=0; }
 u32 n=0; f=fopen(v[4],"wb"); for(int k=0;k<8;k++){ n+=s.n[k]; for(u32 i=0;i<s.n[k];i++) fwrite(&pk_list[k][i],4,1,f);} fclose(f);
 for(int k=0;k<8;k++) for(u32 i=0;i<s.n[k];i++) M[pk_list[k][i]/640/2+1][pk_list[k][i]%640/2+1]=1;      /* painted: with noise, only the ones with company */
 { char name[300]; u32 np=0; snprintf(name,300,"%s.p",v[4]); f=fopen(name,"wb"); for(int y=1;y<241;y++) for(int x=1;x<321;x++){ u8 k=M[y][x]; if(k&&low){ int c=-1; for(int j=y-3;j<=y+3;j++) for(int i=x-3;i<=x+3;i++) if(j>0&&j<241&&i>0&&i<321) c+=M[j][i]; k=c>=low; } np+=k; fputc(k,f); } fclose(f); printf("low light %d, painted %u; ",low,np); }
 printf("base %u B %u: marks %u, median %u, T %u, zones",base,s.kbe,n,s.med,s.T); for(int b=0;b<8;b++) printf(" %u",s.Tbin[b]); printf(", overflow %u\n",s.overflow); }
