/* Three independent applications. LAB_ACTIVITY is selected by lab_config.h.
 * Machine data are deterministic test inputs, not real sensor readings. */
#include "lab_config.h"
#include "lab_io.h"

static void append(char **p, const char *s) { while (*s) *(*p)++ = *s++; **p = 0; }
static void number(char **p, uint32_t n) {
    char d[10]; unsigned k=0;
    do { d[k++]=(char)('0'+n%10u); n/=10u; } while(n);
    while(k) *(*p)++=d[--k]; **p=0;
}
static void temp(char **p, uint32_t t) { number(p,t/10); append(p,"."); number(p,t%10); }
static int due(uint32_t now,uint32_t when) { return (int32_t)(now-when)>=0; }
static uint32_t next_sample;

#if LAB_ACTIVITY == 1
/* Activity A: command parser and nonblocking periodic telemetry. */
static char cmd[16]; static unsigned used; static int overflow;
static int running; static uint32_t count, temperature;
static int eq(const char *a,const char *b) { while(*a && *a==*b){a++;b++;} return *a==*b; }
static void status(void) {
    char out[96], *p=out;
    append(&p,"Machine: "); append(&p,running?"RUNNING":"STOPPED");
    append(&p," | Temp: "); temp(&p,temperature); append(&p," C | Count: ");
    number(&p,count); append(&p,"\r\n"); io_tx(out);
}
static void command(void) {
    cmd[used]=0;
    if(overflow) io_tx("ERR: command too long\r\n");
    else if(eq(cmd,"START")) { running=1; io_led(1); io_tx("OK START\r\n"); status(); }
    else if(eq(cmd,"STOP")) { running=0; io_led(0); io_tx("OK STOP\r\n"); status(); }
    else if(eq(cmd,"RESET")) { count=0; temperature=365; running=0; io_led(0); io_tx("OK RESET\r\n"); status(); }
    else if(eq(cmd,"STATUS")) status();
    else if(used) io_tx("ERR: use START, STOP, RESET, STATUS\r\n");
    used=0; overflow=0;
}
void lab_init(void) {
    used=0; overflow=0; running=0; count=0; temperature=365;
    io_led(0); next_sample=io_now()+1000;
    io_tx("STM32 UART Ready\r\nCommands: START STOP RESET STATUS (Enter)\r\n"); status();
}
void lab_step(void) {
    int c;
    while((c=io_rx())>=0) {
        if(c=='\r'||c=='\n') { if(used||overflow) command(); }
        else if(c==8||c==127) { if(used&&!overflow) --used; }
        else if(c>=32&&c<=126) {
            if(c>='a'&&c<='z') c-='a'-'A';
            if(used<sizeof(cmd)-1&&!overflow) cmd[used++]=(char)c; else overflow=1;
        }
    }
    uint32_t now=io_now();
    if(due(now,next_sample)) {
        next_sample=now+1000;
        if(running) { count+=5; if(temperature<430) temperature++; }
        else if(temperature>365) temperature--;
        status();
    }
}
#elif LAB_ACTIVITY == 2
/* Activity B: W25Q32JV standard SPI, one dedicated 4-KiB sector.
 * 16-byte log records: seq:u32, rpm:u16, temp*10:u16, count:u32,
 * FNV-1a:u32. Little endian. Each record fits within a 256-byte page. */
#define RECORD 16u
#define SECTOR 4096u
#define BASE 0u
static uint32_t slot, sequence; static int healthy;
static int tx(const uint8_t *b,size_t n) { return io_spi(b,0,n); }
static int rx(uint8_t *b,size_t n) { return io_spi(0,b,n); }
static int op(uint8_t c) { io_cs(1); int ok=tx(&c,1); io_cs(0); return ok; }
static int sr(uint8_t *v) { uint8_t c=5; io_cs(1); int ok=tx(&c,1)&&rx(v,1); io_cs(0); return ok; }
static int ready(uint32_t timeout) {
    uint32_t start=io_now(); uint8_t s;
    do { if(!sr(&s)) return 0; if(!(s&1)) return 1; io_delay(1); } while(io_now()-start<timeout);
    return 0;
}
static int enable(void) { uint8_t s; return ready(1000)&&op(6)&&sr(&s)&&(s&2); }
static void address(uint8_t *b,uint8_t c,uint32_t a) { b[0]=c;b[1]=(uint8_t)(a>>16);b[2]=(uint8_t)(a>>8);b[3]=(uint8_t)a; }
static int flash_read(uint32_t a,uint8_t *b,size_t n) {
    uint8_t h[4]; address(h,3,a); io_cs(1); int ok=tx(h,4)&&rx(b,n); io_cs(0); return ok;
}
static int erase(void) {
    uint8_t h[4]; address(h,0x20,BASE); if(!enable()) return 0;
    io_cs(1); int ok=tx(h,4); io_cs(0); return ok&&ready(3000);
}
static int program(uint32_t a,const uint8_t *b,size_t n) {
    uint8_t h[4]; if((a&255u)+n>256u||!enable()) return 0;
    address(h,2,a); io_cs(1); int ok=tx(h,4)&&tx(b,n); io_cs(0); return ok&&ready(1000);
}
static uint32_t get32(const uint8_t *b) { return (uint32_t)b[0]|((uint32_t)b[1]<<8)|((uint32_t)b[2]<<16)|((uint32_t)b[3]<<24); }
static uint16_t get16(const uint8_t *b) { return (uint16_t)(b[0]|((uint16_t)b[1]<<8)); }
static void put32(uint8_t *b,uint32_t v) { for(unsigned i=0;i<4;i++) b[i]=(uint8_t)(v>>(i*8)); }
static void put16(uint8_t *b,uint16_t v) { b[0]=(uint8_t)v; b[1]=(uint8_t)(v>>8); }
static uint32_t hash(const uint8_t *b) { uint32_t h=2166136261u; for(unsigned i=0;i<12;i++) h=(h^b[i])*16777619u; return h; }
static int empty(const uint8_t *b) { for(unsigned i=0;i<RECORD;i++) if(b[i]!=0xff) return 0; return 1; }
static int equal(const uint8_t *a,const uint8_t *b) { for(unsigned i=0;i<RECORD;i++) if(a[i]!=b[i]) return 0; return 1; }
static void fail(const char *s) { healthy=0; io_tx("ERROR: "); io_tx(s); io_tx("\r\n"); }
static int identify(void) {
    uint8_t c=0x9f,id[3]; io_cs(1); int ok=tx(&c,1)&&rx(id,3); io_cs(0);
    if(!ok||id[0]!=0xef||id[1]!=0x40||id[2]!=0x16) return 0;
    io_tx("JEDEC ID: EF 40 16\r\n"); return 1;
}
static void report(const uint8_t *r) {
    char b[112],*p=b; append(&p,"Readback OK | Seq: ");number(&p,get32(r));
    append(&p," | RPM: ");number(&p,get16(r+4)); append(&p," | Temp: ");temp(&p,get16(r+6));
    append(&p," C | Count: ");number(&p,get32(r+8));append(&p,"\r\n");io_tx(b);
}
void lab_init(void) {
    uint8_t r[RECORD]; slot=0; sequence=1; healthy=1; io_cs(0); io_delay(20);
    io_tx("SPI Data Logger\r\n");
    if(!ready(1000)||!identify()){fail("W25Q32JV absent or wrong JEDEC ID");return;}
    /* Resume from nonvolatile records. Stop on corruption rather than silently erase. */
    for(;slot<SECTOR/RECORD;slot++) {
        if(!flash_read(BASE+slot*RECORD,r,RECORD)){fail("scan failed");return;}
        if(empty(r)) break;
        if(hash(r)!=get32(r+12)){fail("invalid log record; inspect flash");return;}
        sequence=get32(r)+1u;
    }
    next_sample=io_now();
}
void lab_step(void) {
    if(!healthy||!due(io_now(),next_sample)) return;
    next_sample=io_now()+2000;
    if(slot==SECTOR/RECORD) { if(!erase()){fail("sector erase failed");return;} slot=0; io_tx("Log sector erased (full)\r\n"); }
    uint32_t k=sequence-1u; uint8_t r[RECORD],back[RECORD];
    put32(r,sequence);put16(r+4,(uint16_t)(1450+10*(k%10)));
    put16(r+6,(uint16_t)(428+k%8));put32(r+8,256u+8u*k);put32(r+12,hash(r));
    uint32_t a=BASE+slot*RECORD;
    if(!program(a,r,RECORD)){fail("page program failed");return;}
    io_tx("Writing data ... OK\r\n");
    if(!flash_read(a,back,RECORD)||!equal(r,back)||hash(back)!=get32(back+12)){fail("readback mismatch");return;}
    report(back); slot++; sequence++;
}
#elif LAB_ACTIVITY == 3
/* Activity C: PCF8574 + HD44780, common backpack pin mapping.
 * P0 RS, P1 RW=0, P2 E, P3 backlight, P4-P7 D4-D7. */
#ifndef LCD_ADDR
#define LCD_ADDR 0x27u
#endif
static int lcd_ok; static uint32_t frame;
static int nibble(uint8_t n,int rs) {
    uint8_t v=(uint8_t)((n<<4)|0x08|(rs?1:0));
    uint8_t seq[3]={v,(uint8_t)(v|4),v}; return io_i2c(LCD_ADDR,seq,3);
}
static int byte(uint8_t v,int rs) {
    if(!nibble(v>>4,rs)||!nibble(v&15,rs)) return 0;
    if(!rs&&(v==1||v==2)) io_delay(3); /* clear/home need longer */
    return 1;
}
static int init_lcd(void) {
    io_delay(50);
    if(!nibble(3,0))return 0;io_delay(5);
    if(!nibble(3,0))return 0;io_delay(1);
    if(!nibble(3,0))return 0;io_delay(1);
    if(!nibble(2,0))return 0;io_delay(1);
    return byte(0x28,0)&&byte(0x08,0)&&byte(0x01,0)&&byte(0x06,0)&&byte(0x0c,0);
}
static int line(unsigned row,const char *s) {
    if(!byte(row?0xc0:0x80,0))return 0;
    for(unsigned i=0;i<16;i++) { uint8_t c=*s?(uint8_t)*s++:' '; if(!byte(c,1))return 0; }
    return 1;
}
void lab_init(void) { frame=0; lcd_ok=init_lcd(); next_sample=io_now(); io_tx(lcd_ok?"I2C LCD Ready (PCF8574)\r\n":"ERROR: LCD I2C no ACK; check address/wiring\r\n"); }
void lab_step(void) {
    if(!due(io_now(),next_sample)) return; next_sample=io_now()+1000;
    if(!lcd_ok){lcd_ok=init_lcd();if(!lcd_ok){io_tx("ERROR: LCD I2C retry failed\r\n");return;}io_tx("I2C LCD recovered\r\n");}
    uint32_t f=frame%10, running=f<7;
    char a[24], b[24],*p=a; append(&p,"RPM: ");number(&p,running?1450+10*f:0);append(&p,running?" RUN":" IDLE");
    p=b;append(&p,"Temp: ");temp(&p,428+f);append(&p," C");
    if(!line(0,a)||!line(1,b)){lcd_ok=0;io_tx("ERROR: LCD transfer failed\r\n");return;}
    io_tx(a);io_tx(" | ");io_tx(b);io_tx("\r\n");frame++;
}
#else
#error Unsupported activity
#endif
