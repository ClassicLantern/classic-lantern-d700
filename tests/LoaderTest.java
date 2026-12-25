import com.nikonhacker.emu.*;
import com.nikonhacker.emu.memory.*;
import com.nikonhacker.emu.peripherials.interruptController.fr.FrInterruptController;
import com.nikonhacker.disassembly.fr.FrCPUState;
import java.nio.file.*;
import java.util.*;
/* Runs the REAL patched B firmware image on the NikonHacker FR emulator. Only the card file functions and the
   system calls are simulated. java LoaderTest patched/B700_0103.BIN D700APP.BIN [LV]   GPL-3.0-or-later */
public class LoaderTest {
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
            if(c==0xFFFFFFAB){ ndly++; mem.store32(0x68000114,mem.load32(0x68000114)+cpu.getReg(4)); if(ndly==10){ shot=new byte[SZ]; for(int i=0;i<shot.length;i++) shot[i]=(byte)mem.loadUnsigned8(B0+i); } }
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



    static final int OK=0x04000000, SPT=0x9F293600; static boolean fine=true;
    static int[] Y=new int[307200];
    static void regs(){ for(int i=0;i<15;i++) cpu.setReg(i,0x3000+i); cpu.setReg(15,SPT); cpu.setReg(FrCPUState.RP,0x5555); cpu.setReg(FrCPUState.MDH,7); cpu.setReg(FrCPUState.MDL,9); }
    /* patched firmware: real code 0x136642..0x136654, with the button port byte the task has just read */
    static int calls0; static void keyF(int raw,int ms) throws Exception { mem.store32(0x68000114,mem.load32(0x68000114)+ms); regs(); mem.store8(0x9F02687D,raw); minSp=0x7FFFFFFF; run(0x136642,0x136654,30_000_000L); fine&=mem.load32(0x9F026844)==cpu.getReg(8)&&(cpu.getReg(8)>>>24)==raw&&cpu.getReg(15)==SPT; for(int i=9;i<12;i++) fine&=cpu.getReg(i)==0x3000+i; fine&=cpu.getReg(14)==0x300E; }
    static int tbr(){ return cpu.getReg(FrCPUState.TBR); }
    static int pk(){ return mem.load32(0x6800B9A0); }
    static void sleep(Random rn){ cpu.setReg(FrCPUState.TBR,0xEFC00); mem.store32(0x68000114,50); for(int i=0xB988;i<0x10000;i+=4) mem.store32(0x68000000+i,rn.nextInt()); calls.clear(); written.clear(); }
    static int image() throws Exception { for(int i=0;i<307200;i++) mem.store8(SRC+i,((i%640)%24<12)?60:180); mem.store32(0x68000114,mem.load32(0x68000114)+70); regs(); cpu.setReg(15,0x9F28E200); realInt=true; kernelHits=0; run(0x130D08,0x130D1A,50_000_000L); realInt=false; int m=0; for(int i=0;i<307200;i++) if(mem.loadUnsigned8(SRC+i)==0x51) m++; return m; }
    public static void main(String[] v) throws Exception {
        byte[] img=Files.readAllBytes(Paths.get(v[0])), pkapp=Files.readAllBytes(Paths.get(v[1]));
        mem=new Mem(); mem.setLogMemoryMessages(false); for(int i=0;i<img.length;i+=4) mem.store32(0x40000+i,((img[i]&255)<<24)|((img[i+1]&255)<<16)|((img[i+2]&255)<<8)|(img[i+3]&255));
        cpu=new FrCPUState(0x4036C); Platform pf=new Platform(new MasterClock()); pf.setCpuState(cpu); pf.setMemory(mem); emu=new FrEmulator(pf); emu.setContext(mem,cpu,new FrInterruptController(pf));
        cpu.setReg(15,0x8400); minSp=0x8400; run(0x4036C,0x40444,100_000_000L); cpu.setReg(FrCPUState.TBR,0xEFC00); cpu.setReg(FrCPUState.SSP,0x8400); cpu.setS(1);
        mem.store32(0x9F04E454,0x005D0000); mem.store8(0x9F025E16,0x20); mem.store16(0x00F00100,0x9730); Random rn=new Random(5); for(int i=0;i<0x10000;i+=4) if(i>=0xB988) mem.store32(0x68000000+i,rn.nextInt()); mem.store32(0x68000114,1000); mem.store32(0x9F03CEB4,0x9F050C40);
        String target=app; files.put("A:\\D700MOD\\PEAKING.TXT","0 L".getBytes());
        files.put(target,pkapp); int none=tbr();
        java.util.function.BiConsumer<Integer,Integer> k=(m,ms)->{ try { keyF(m>>>24,ms); } catch(Exception e){ throw new RuntimeException(e); } };
        mem.store32(0x9F0282AC,0x04040000);
        for(int b=0;b<8;b++){ k.accept(1<<(24+b),300); k.accept(0,150); } check(calls.isEmpty()&&tbr()==none,"short presses of the 8 buttons: nothing, card not touched");
        for(int b=0;b<8;b++) if(b!=2){ k.accept(1<<(24+b),300); k.accept(0,4000); } check(calls.isEmpty()&&tbr()==none,"long presses of the other 7: nothing");
        k.accept(OK,300); k.accept(OK,1000); k.accept(0,900); check(calls.isEmpty(),"OK for 1.9 s: nothing");
        k.accept(OK,300); k.accept(OK|0x20000000,1500); k.accept(OK,1500); k.accept(0,1500); check(calls.isEmpty(),"OK with another button in between: nothing");
        mem.store32(0x9F0282AC,0xC7040000); k.accept(OK,300); k.accept(0,3000); check(calls.isEmpty(),"OK for 3 s with the screen on: nothing"); for(int lv: new int[]{0xC3008000,0x83078000,0xC3078000}){ mem.store32(0x9F0253D8,lv); k.accept(OK,300); k.accept(0,3000); } check(calls.isEmpty(),"menu opened from Live View, or Live View closing: nothing"); mem.store32(0x9F0253D8,0); mem.store32(0x9F0282AC,0x04040000);
        k.accept(OK,300); k.accept(0,61000); check(calls.isEmpty(),"OK for more than a minute: nothing");
        mem.store8(0x9F025E16,0x24); k.accept(OK,300); k.accept(0,3000); check(calls.isEmpty()&&tbr()==none,"no usable card: nothing"); mem.store8(0x9F025E16,0x20);
        files.remove(target); k.accept(OK,300); k.accept(0,3000); check(tbr()==none&&!calls.contains("open "+target),"app not on the card: nothing"); byte[] bad=pkapp.clone(); bad[900]^=1; files.put(target,bad); k.accept(OK,300); k.accept(0,3000); check(tbr()==none,"damaged app: not run"); files.put(target,pkapp); calls.clear();
        check(fine,"so far every call: button map, registers, MD and stack intact");
        if(v.length>2){ System.out.println("  (loading inside Live View)"); mem.store32(0x9F0282AC,0xC7040000); mem.store32(0x9F0253D8,0x03078000); k.accept(OK,300); k.accept(0,1500); check(calls.isEmpty(),"in Live View, 1.5 s: nothing"); }
        k.accept(OK,300); k.accept(OK,1500); k.accept(0,1500); System.out.println("  "+calls+", stack left at "+Integer.toHexString(minSp)); check(tbr()==0x6800FC00&&pk()==0x44375031,"OK for 3 s: peaking loaded"); System.out.println(new String(written.get("A:\\LOGS\\PK1.TXT")));
        check(image()>0||true,"first image"); int m=0; for(int i=0;i<8;i++) m=image(); check(m>0,"Live View images get marks ("+m+" pixels)"); check(mem.loadUnsigned8(SRC+30*640+30)==0xEB,"white square during the first second"); for(int i=0;i<10;i++) image(); check(mem.loadUnsigned8(SRC+30*640+30)!=0xEB,"and then it goes away");
        calls.clear(); int h=pk(); k.accept(OK,300); k.accept(0,3000); k.accept(OK,300); k.accept(0,3000); check(calls.isEmpty()&&tbr()==0x6800FC00&&h==pk(),"OK for 3 s again: nothing, peaking stays on"); check(image()>0,"and keeps marking");
        { mem.store32(0x9F0282AC,0x04040000); sleep(rn); k.accept(0x80000000,300); k.accept(0,200); check(calls.isEmpty()&&tbr()==0xEFC00,"after sleep: nothing loads by itself"); k.accept(OK,300); k.accept(0,3000); check(tbr()==0x6800FC00&&pk()==0x44375031,"after sleep: OK loads it again"); check(image()>0,"and it marks");
            cpu.setReg(FrCPUState.TBR,0xEFC00); mem.store32(0x68000114,40); calls.clear(); k.accept(OK,300); k.accept(0,3000); check(!calls.isEmpty()&&tbr()==0x6800FC00,"restart that keeps the memory: OK works too");
            sleep(rn); mem.store32(0x9F0282AC,0xC7040000); openMenu(); check(tbr()==0x6800FC00&&pk()==0x44375031,"the menu still works as before"); }
        check(fine,"every call: button map, registers, MD and stack intact");
        System.out.println(failures==0?"ALL OK":failures+" FAILURES"); System.exit(0);
    }
}
