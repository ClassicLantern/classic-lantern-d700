import com.nikonhacker.emu.*;
import com.nikonhacker.emu.memory.*;
import com.nikonhacker.emu.peripherials.interruptController.fr.FrInterruptController;
import com.nikonhacker.disassembly.fr.FrCPUState;
import java.nio.file.*;
import java.util.*;
/* Runs the REAL patched B firmware image on the NikonHacker FR emulator. Only the card file functions and the
   system calls are simulated. java PeakingTest patched/B700_0103.BIN D700APP.BIN outdir
   instructions_per_ms scene.raw images reference.bin settings (see README.md)   GPL-3.0-or-later */
public class PeakingTest {
    static final int STOP=0x00F00000, STAT=0x14EB0A, OPEN=0x14E904, READ=0x14E95C, CLOSE=0x14E930, CREATE=0x14EA7A, WRITE=0x14E9B8, SEEK=0x14EA40, SYNC=0x14F0B2, NOTIFY=0x12D3C8;
    static final int CEB4=0x9F03CEB4, NODE=0x9F03E000, UISP=0x9F29BE00, SRC=0x9EE7B8A0, B0=0x9E1E28A0, B1=0x9E2530A0, SZ=0x70800, BUF=0x9EE0B0A0;
    static class Mem extends DebuggableMemory { boolean rec=false; TreeMap<Integer,Integer> pages=new TreeMap<>();
        Mem(){ super(false); }
        void r(int a){ if(rec) pages.merge(a&~0xFF,1,Integer::sum); }
        public void store8(int a,int v,AccessSource x){ r(a); super.store8(a,v,x); } public void store16(int a,int v,AccessSource x){ r(a); super.store16(a,v,x); } public void store32(int a,int v,AccessSource x){ r(a); super.store32(a,v,x); } }
    static Mem mem; static FrCPUState cpu; static FrEmulator emu; static Map<String,byte[]> files=new TreeMap<>(); static Map<String,byte[]> written=new TreeMap<>();
    static List<String> calls=new ArrayList<>(); static String openName; static int pos, ndly, minSp, readErr=0, failures=0; static byte[] shot; static int refresh=0; static Set<Integer> codes=new TreeSet<>();
    static String cstr(int a){ StringBuilder s=new StringBuilder(); for(int c;(c=mem.loadUnsigned8(a++))!=0;) s.append((char)c); return s.toString(); }
    static void ret(int v){ cpu.setReg(4,v); for(int i: new int[]{0,1,2,3,5,6,7,12,13}) cpu.setReg(i,0xDEAD0000+i); cpu.pc=cpu.getReg(FrCPUState.RP); }
    static boolean KEYT=Boolean.getBoolean("keys"), okk=true; static byte[] offshot; static int lastIn=0, GAP=Integer.getInteger("gap",40); static boolean realInt=false; static int kernelHits=0; static int[] kregs=new int[16]; static int kRP, IPMS=20000; static long tick=0;
    static long[] prof=new long[0x2400];
    static boolean intercept(){
        int pc=cpu.pc; if(realInt&&pc>=0x6800B9A0&&pc<0x6800DDA0) prof[(pc-0x6800B9A0)]++; if(++tick%IPMS==0) mem.store32(0x68000114,mem.load32(0x68000114)+1);
        if(realInt&&pc==0x40668){ for(int i=0;i<16;i++) kregs[i]=cpu.getReg(i); kregs[14]=mem.load32(cpu.getReg(15)); kRP=cpu.getReg(FrCPUState.RP); kernelHits++; cpu.setReg(14,kregs[14]); cpu.setReg(15,cpu.getReg(15)+4); cpu.setReg(4,0); cpu.setReg(12,0); cpu.pc=0x00F00100; return true; }
        if(pc==STAT){ String n=cstr(cpu.getReg(4)); calls.add("stat "+n); byte[] f=files.get(n); if(f==null){ret(0x80000010);return true;} for(int i=0;i<24;i+=4) mem.store32(cpu.getReg(5)+i,0x11111111); mem.store32(cpu.getReg(5)+0x14,f.length); ret(0); return true; }
        if(pc==OPEN){ String n=cstr(cpu.getReg(4)); calls.add("open "+n); if(!files.containsKey(n)){ret(-2);return true;} openName=n; pos=0; ret(7); return true; }
        if(pc==SEEK){ pos=cpu.getReg(5); mem.store32(cpu.getReg(7),pos); ret(0); return true; }
        if(pc==READ){ byte[] f=files.get(openName); int b=cpu.getReg(5), n=Math.min(cpu.getReg(6),f.length-pos), d=cpu.getReg(7); if(readErr!=0){ calls.add("read error"); mem.store32(d,0); ret(readErr); return true; } for(int i=0;i<n;i++) mem.store8(b+i,f[pos+i]&0xFF); pos+=n; mem.store32(d,n); calls.add("read "+n); ret(0); return true; }
        if(pc==CLOSE){ calls.add("close"); ret(0); return true; }
        if(pc==0x14B76C){ ret(0); return true; } if(pc==SYNC){ calls.add("sync"); ret(0); return true; }
        if(pc==NOTIFY){ calls.add("notify "+cpu.getReg(4)); ret(0); return true; }
        if(pc==CREATE){ openName=cstr(cpu.getReg(4)); calls.add("create "+openName); ret(9); return true; }
        if(pc==WRITE){ int b=cpu.getReg(5), n=cpu.getReg(6); byte[] o=new byte[n]; for(int i=0;i<n;i++) o[i]=(byte)mem.loadUnsigned8(b+i); written.put(openName,o); mem.store32(cpu.getReg(7),n); calls.add("write "+n); ret(0); return true; }
        if(!realInt&&mem.loadUnsigned16(pc)==0x1F40){ int c=cpu.getReg(12); codes.add(c); if(c==0xFFFFFFD0&&cpu.getReg(4)==0x11&&cpu.getReg(5)==8) refresh++;
            if(c==0xFFFFFFAB){ ndly++; mem.store32(0x68000114,mem.load32(0x68000114)+cpu.getReg(4)); if(ndly==4){ shot=new byte[SZ]; for(int i=0;i<shot.length;i++) shot[i]=(byte)mem.loadUnsigned8(B0+i); } }
            cpu.setReg(12,0); cpu.pc=pc+2; return true; }
        return false; }
    static long run(int from,int stop,long max) throws Exception { cpu.pc=from; long n=0; while(cpu.pc!=stop){ if(!intercept()) emu.onClockTick(); int sp=cpu.getReg(15); if(sp<minSp) minSp=sp; if(++n>max) throw new RuntimeException("does not end, pc="+Integer.toHexString(cpu.pc)); } return n; }
    static void check(boolean c,String s){ System.out.println((c?"  ok:   ":"  FAIL: ")+s); if(!c) failures++; }
    static byte[] pkg(byte[] g){ return g.clone(); }
    /* what the camera executes when entering the settings menu: real code at 0x229674..0x22968E */
    static long openMenu() throws Exception {
        calls.clear(); written.clear(); ndly=0; minSp=UISP; mem.pages.clear();
        for(int i=0;i<14;i++) cpu.setReg(i,0x50500000+i*0x111); cpu.setReg(8,CEB4); cpu.setReg(14,UISP+0x20); cpu.setReg(15,UISP);
        mem.store32(CEB4,NODE); mem.store16(NODE+0x12,282); mem.rec=true; long n=run(0x229674,0x22968E,3_000_000_000L); mem.rec=false;
        boolean k=cpu.getReg(8)==CEB4&&cpu.getReg(15)==UISP&&cpu.getReg(14)==UISP+0x20; for(int i=9;i<=11;i++) k&=cpu.getReg(i)==0x50500000+i*0x111;
        check(k,"registers and stack intact; stack used "+(UISP-minSp)+" bytes"); return n; }
    static String app="A:\\D700MOD\\D700APP.BIN";
    static boolean ran(){ return ndly>0; }
    static void onlyAllowed(String what){ StringBuilder bad=new StringBuilder(); for(int p: mem.pages.keySet()){ long a=p&0xFFFFFFFFL; boolean ok=(a>=(UISP&0xFFFFFFFFL)-0x800&&a<=(UISP&0xFFFFFFFFL)) || (a>=0x9EE0B000L&&a<0x9EEEC0A0L) || (a>=0x9E1E2800L&&a<0x9E2C38A0L) || a==0x9F028200L || a==0x9F058400L || a==0x9F058500L || a==0x9F04C700L || a==0x9F029500L || a==0x9F025E00L || a==0x70000000L || a==0x68000100L || a==0x300L; if(!ok) bad.append(Long.toHexString(a)).append(' '); } check(bad.length()==0,what+(bad.length()>0?" -> "+bad.substring(0,Math.min(200,bad.length())):"")); }

    static int[] Y=new int[307200]; static boolean REAL=false; static int[] pic=new int[307200];
    static void scene(){ Random r=new Random(7); for(int y=0;y<480;y++) for(int x=0;x<640;x++){ double v=0; if(REAL) v=pic[y*640+x]; else if(y>=28&&y<452){ int per=24; double e=(x%per<per/2)?60:180; if(x>=320){ int d=x%per; double ph=(d<12)?d:24-d; e=60+120*Math.max(0,Math.min(1,(ph)/12.0)); } v=e+r.nextGaussian()*1.0; } Y[y*640+x]=(int)Math.max(0,Math.min(255,Math.round(v))); } }
    static void frame(){ for(int i=0;i<307200;i+=4) mem.store32(SRC+i,Y[i]<<24|Y[i+1]<<16|Y[i+2]<<8|Y[i+3]); for(int i=0x4B000;i<SZ;i+=4) mem.store32(SRC+i,0x80808080); }
    static byte[] grab(){ byte[] o=new byte[SZ]; for(int i=0;i<SZ;i++) o[i]=(byte)mem.loadUnsigned8(SRC+i); return o; }
    static int st(int i){ /* res_stat word */ return mem.load32(mem.load32(0x6800B9A0+24)+4*i); }
    public static void main(String[] v) throws Exception {
        byte[] img=Files.readAllBytes(Paths.get(v[0])), good=Files.readAllBytes(Paths.get(v[1])); if(v.length>3) IPMS=Integer.parseInt(v[3]);
        mem=new Mem(); mem.setLogMemoryMessages(false); for(int i=0;i<img.length;i+=4) mem.store32(0x40000+i,((img[i]&255)<<24)|((img[i+1]&255)<<16)|((img[i+2]&255)<<8)|(img[i+3]&255));
        cpu=new FrCPUState(0x4036C); Platform pf=new Platform(new MasterClock()); pf.setCpuState(cpu); pf.setMemory(mem); emu=new FrEmulator(pf); emu.setContext(mem,cpu,new FrInterruptController(pf));
        cpu.setReg(15,0x8400); minSp=0x8400; run(0x4036C,0x40444,100_000_000L); cpu.setReg(FrCPUState.TBR,0xEFC00); cpu.setReg(FrCPUState.SSP,0x8400); cpu.setS(1);
        mem.store32(0x9F04E454,0x005D0000); mem.store8(0x9F025E16,0x20); mem.store16(0x00F00100,0x9730);
        Random rn=new Random(3); for(int i=0;i<0x10000;i+=4) mem.store32(0x68000000+i,rn.nextInt()); mem.store32(0x68000114,1000); mem.store32(0x9F0253D8,0x43008000);
        int[] low=new int[0x2E62]; for(int i=0;i<low.length;i++) low[i]=mem.load32(0x68000000+4*i);
        /* 1. install */
        files.put(app,good); files.put("A:\\D700MOD\\PEAKING.TXT",((v.length>7?v[7]:"")+" L").getBytes()); openMenu(); System.out.println(calls); System.out.println(new String(written.get("A:\\LOGS\\PK1.TXT")));
        check(cpu.getReg(FrCPUState.TBR)==0x6800FC00,"interrupt table now in on-chip RAM"); check(cpu.getReg(FrCPUState.SSP)==0x8400,"system stack level");
        int diff=0; for(int i=0;i<256;i++) if(mem.load32(0x6800FC00+4*i)!=mem.load32(0xEFC00+4*i)) diff++; check(diff==1,"only one vector changed ("+diff+")");
        boolean ok=true; for(int i=0;i<low.length;i++) ok&= i==0x45 || low[i]==mem.load32(0x68000000+4*i); check(ok,"firmware's on-chip RAM (below B988) untouched");
        Files.write(Paths.get(v[2]+"/on.bin"),shot);
        /* 2. any other system call reaches the original handler with every register intact */
        realInt=true; cpu.setReg(15,0x9F28E200);
        mem.store16(0x00F00200,0x1F40); mem.store16(0x00F00202,0x9FA0); for(int i=0;i<15;i++) cpu.setReg(i,0x1000+i); cpu.setReg(15,0x9F28E200); cpu.setReg(FrCPUState.RP,0x7777); check(cpu.getS()==1,"task mode kept");
        kernelHits=0; long n=run(0x00F00200,0x00F00202,1000); ok=kernelHits==1&&kRP==0x7777; for(int i=0;i<15;i++) ok&=kregs[i]==0x1000+i; for(int i=0;i<15;i++) if(i!=4&&i!=12) ok&=cpu.getReg(i)==0x1000+i; check(ok&&cpu.getReg(15)==0x9F28E200,"other system calls pass through intact, "+n+" instructions"); check(st(0)==0,"and are not counted as images");
        /* 3. Live View images through the real firmware code 0x130D08..0x130D1A */
        if(v.length>4){ REAL=true; byte[] pb=Files.readAllBytes(Paths.get(v[4])); for(int i=0;i<307200;i++) pic[i]=pb[i]&255; } scene(); byte[] ph1=null; long max=0; int N=v.length>5?Integer.parseInt(v[5]):180; ok=true;
        for(int f=0;f<N;f++){ frame(); { int P=Integer.getInteger("period",0); if(P>0&&f>0) mem.store32(0x68000114,Math.max(mem.load32(0x68000114)+Math.min(GAP,12),lastIn+P)); else mem.store32(0x68000114,mem.load32(0x68000114)+GAP); lastIn=mem.load32(0x68000114); }
            for(int i=0;i<15;i++) cpu.setReg(i,0x2000+i); cpu.setReg(15,0x9F28E200); cpu.setReg(FrCPUState.RP,0x130D08); cpu.setReg(FrCPUState.MDH,0x31); cpu.setReg(FrCPUState.MDL,0x32); kernelHits=0; minSp=0x7FFFFFFF; 
            long t0=tick; run(0x130D08,0x130D1A,50_000_000L); max=Math.max(max,tick-t0);
            ok&=kernelHits==1&&kregs[4]==0x11&&kregs[5]==8&&kregs[12]==-0x30&&cpu.getReg(15)==0x9F28E200&&cpu.getReg(FrCPUState.SSP)==0x8400&&cpu.getReg(FrCPUState.MDH)==0x31&&cpu.getReg(FrCPUState.MDL)==0x32&&cpu.getReg(FrCPUState.RP)==0x130D08; for(int i=6;i<12;i++) ok&=cpu.getReg(i)==0x2000+i; ok&=cpu.getReg(14)==0x200E;
            if(f==5) ph1=grab(); if(f==20) mem.pages.size(); }
        check(ok,"every image: exactly one refresh call, registers, MD and both stacks intact"); check(st(0)==N,"images counted "+st(0)); System.out.println("  max instructions per image "+max+", rounds "+st(15)+", full images "+st(16)+", analysis us/row "+(1000L*st(12)/Math.max(1,st(13)))+", max ms "+st(14)+", paint max ms "+st(18)+", stack left at "+Integer.toHexString(st(38)));
        Files.write(Paths.get(v[2]+"/ph1.bin"),ph1); Files.write(Paths.get(v[2]+"/ph2.bin"),grab());
        if(System.getProperty("prof")!=null){ StringBuilder b=new StringBuilder(); for(int i=0;i<prof.length;i++) if(prof[i]>0) b.append(Integer.toHexString(0x6800B9A0+i)).append(' ').append(prof[i]).append('\n'); Files.write(Paths.get(System.getProperty("prof")),b.toString().getBytes()); }
        /* 4. the marks against the ones given by the original D600 algorithm on the PC (tests/host/d600ref.c) */
        byte[] rf=Files.readAllBytes(Paths.get(v[6])); boolean[] want=new boolean[76800], have=new boolean[76800]; int tot=0,bad=0;
        for(int i=0;i<rf.length;i+=4){ int k=(rf[i]&255)|(rf[i+1]&255)<<8|(rf[i+2]&255)<<16|(rf[i+3]&255)<<24; want[(k/640)/2*320+(k%640)/2]=true; }
        int map=mem.load32(0x6800B9A0+32); for(int i=0;i<76800;i++){ have[i]=(mem.load32(map+i/320*40+(i%320)/32*4)&(0x80000000>>>(i%320&31)))!=0; if(want[i]) tot++; if(want[i]!=have[i]) bad++; }
        check(bad==0,"marks identical to the D600's: "+tot+" cells, "+bad+" differences");
        byte[] pt=Files.readAllBytes(Paths.get(v[6]+".p")); int pb=0,pn=0; byte[] scr=Files.readAllBytes(Paths.get(v[2]+"/ph2.bin")); for(int i=0;i<76800;i++){ int y=i/320*2,x=i%320*2; boolean on=(scr[0x4B000+i]&255)==90&&(scr[0x5DC00+i]&255)==240&&(scr[y*640+x]&255)==0x51&&(scr[y*640+641+x]&255)==0x51; if(on) pn++; if(on!=(pt[i]!=0)) pb++; }
        check(pb==0,"painted on the screen: "+pn+" cells, "+pb+" differences with the reference");
        /* 5. opened again: nothing changes, only the log */
        realInt=false; int H=0; for(int i=0;i<3344;i+=4) H=H*31+mem.load32(0x6800B9A0+i); int fr=st(0); files.put("A:\\LOGS\\PK1.TXT",new byte[10]); openMenu(); System.out.println(calls); System.out.println(new String(written.get("A:\\LOGS\\PK2.TXT")));
        int H2=0; for(int i=0;i<3344;i+=4) H2=H2*31+mem.load32(0x6800B9A0+i); check(cpu.getReg(FrCPUState.TBR)==0x6800FC00&&H==H2&&st(0)==fr&&mem.load32(0x6800FC00+0x3FC-0x100)==mem.load32(0x6800B9A4),"opened again: peaking stays on, code and counters untouched");
        byte[] lv=written.get("A:\\LOGS\\LV2.BIN"); if(v.length<=7||!v[7].contains("C")) check(lv==null,"no capture unless asked"); else { int d=0; for(int i=good.length+16;i<307200;i++) if((lv[i]&255)!=Y[i]) d++; check(d==0&&lv.length==SZ,"clean image saved"); } check(written.get("A:\\LOGS\\MAP2.BIN").length==9600,"map saved"); Files.write(Paths.get(v[2]+"/off.bin"),shot==null?new byte[SZ]:shot);
        files.put("A:\\D700MOD\\PEAKING.TXT","0".getBytes()); openMenu(); check(written.isEmpty()&&cpu.getReg(FrCPUState.TBR)==0x6800FC00,"without L: nothing is written to the card");
        realInt=true; frame(); cpu.setReg(15,0x9F28E200); kernelHits=0; run(0x130D08,0x130D1A,50_000_000L); check(st(0)==fr+1&&kernelHits==1,"and it keeps working on the next image"); realInt=false;
        /* 6. after sleep: everything lost, one more opening installs it again without logs */
        cpu.setReg(FrCPUState.TBR,0xEFC00); for(int i=0xB988;i<0x10000;i+=4) mem.store32(0x68000000+i,rn.nextInt()); openMenu(); check(cpu.getReg(FrCPUState.TBR)==0x6800FC00&&written.isEmpty()&&st(0)==0,"after sleep: installed again, no logs");
        /* 7. unknown firmware: must refuse */
        cpu.setReg(FrCPUState.TBR,0xEFC00); files.remove("A:\\LOGS\\PK1.TXT"); mem.store16(0x130D1A,0x1234); openMenu(); check(cpu.getReg(FrCPUState.TBR)==0xEFC00&&written.containsKey("A:\\LOGS\\PK1.TXT")&&new String(written.get("A:\\LOGS\\PK1.TXT")).contains("result        00000001"),"different firmware: refuses to install");
        System.out.println(failures==0?"ALL OK":failures+" FAILURES"); System.exit(0);
    }
}
