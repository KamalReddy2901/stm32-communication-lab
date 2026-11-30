/* Native C tests of the same lab.c compiled for target; modeled peripherals.
 * NOT instruction-level STM32 emulation or Proteus. Assertions test semantics. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "lab_config.h"
#include "lab_io.h"
static uint32_t now;
static char output[65536];static size_t outlen;static int quiet;
static int led;static const char *input;
void io_init(void){}
uint32_t io_now(void){return now;}
void io_delay(uint32_t ms){now+=ms;}
int io_rx(void){return input&&*input?(unsigned char)*input++:-1;}
void io_tx(const char *s){if(quiet)return;size_t n=strlen(s);assert(outlen+n<sizeof output);memcpy(output+outlen,s,n+1);outlen+=n;fputs(s,stdout);}
void io_led(int on){led=on;}
static void clear_output(void){outlen=0;output[0]=0;}
static void pass(const char *s){printf("[PASS] %s\n",s);}
#if LAB_ACTIVITY==1
void io_cs(int v){(void)v;}
int io_spi(const uint8_t *a,uint8_t *b,size_t n){(void)a;(void)b;(void)n;return 0;}
int io_i2c(uint8_t a,const uint8_t *b,size_t n){(void)a;(void)b;(void)n;return 0;}
static void send(const char *s){printf("> %s\n",s);input=s;lab_step();}
int main(void){
    puts("=== A / UART: host model ===");lab_init();assert(!led&&strstr(output,"STOPPED"));pass("initial state and LED off");
    send("start\r\n");assert(led&&strstr(output,"OK START"));pass("case-insensitive START; CRLF not double-executed");
    now+=1000;lab_step();assert(strstr(output,"Temp: 36.6 C | Count: 5"));pass("one running sample increments count");
    now+=1000;lab_step();assert(strstr(output,"Count: 10"));send("STOP\r");assert(!led&&strstr(output,"OK STOP"));
    clear_output();now+=1000;lab_step();assert(strstr(output,"STOPPED")&&strstr(output,"Count: 10"));pass("STOP freezes count and LED off");
    send("STATUS\n");send("BAD\n");assert(strstr(output,"ERR: use"));send("ABCDEFGHIJKLMNOPQRST\n");assert(strstr(output,"too long"));pass("STATUS, unknown and overlong commands");
    clear_output();send("RESET\n");assert(!led&&strstr(output,"Temp: 36.5 C | Count: 0"));pass("RESET clears counter and restores defaults");
    puts("RESULT: 6 checks passed (host peripheral model; no Proteus run).");return 0;
}
#elif LAB_ACTIVITY==2
static uint8_t memory[4096],opcode,wel;static unsigned selected,offset,addr,programs,erases,reads;static uint32_t busy_until;static int badid,corrupt;
void io_cs(int v){
    if(v){assert(!selected);selected=1;offset=0;addr=0;opcode=0;return;}
    if(!selected)return;
    if(opcode==6){assert(offset==1&&now>=busy_until);wel=1;}
    if(opcode==0x20){assert(offset==4&&wel&&addr==0);memset(memory,0xff,sizeof memory);wel=0;erases++;busy_until=now+20;}
    if(opcode==2){assert(offset==20&&wel);wel=0;programs++;busy_until=now+3;}
    if(opcode==3)reads++;
    selected=0;
}
int io_spi(const uint8_t *tx,uint8_t *rx,size_t n){
    assert(selected);
    for(size_t i=0;i<n;i++,offset++){
        uint8_t t=tx?tx[i]:0xff,r=0xff;
        if(offset==0){opcode=t;assert(opcode==5||now>=busy_until);}
        else if(opcode==5){r=(uint8_t)((now<busy_until?1:0)|(wel?2:0));}
        else if(opcode==0x9f){const uint8_t id[]={0xef,0x40,0x16};assert(offset<=3);r=badid?0xff:id[offset-1];}
        else if(opcode==2||opcode==3||opcode==0x20){
            if(offset<=3)addr=(addr<<8)|t;
            else{unsigned a=addr+offset-4;assert(a<sizeof memory);
                if(opcode==2){assert(wel&&(a/256)==(addr/256));assert((memory[a]&t)==t);memory[a]&=t;}
                else if(opcode==3){r=memory[a];if(corrupt&&offset==4)r^=1;}
            }
        }
        if(rx)rx[i]=r;
    }return 1;
}
int io_i2c(uint8_t a,const uint8_t *b,size_t n){(void)a;(void)b;(void)n;return 0;}
static void sample(void){now+=2000;lab_step();}
int main(void){
    puts("=== B / SPI: host W25Q32JV model ===");memset(memory,0xff,sizeof memory);
    lab_init();lab_step();assert(programs==1&&strstr(output,"Seq: 1 | RPM: 1450 | Temp: 42.8 C | Count: 256"));pass("JEDEC ID, WEL, BUSY polling, 16-byte readback");
    sample();assert(programs==2&&strstr(output,"Seq: 2"));pass("periodic record at next slot");
    lab_init();lab_step();assert(programs==3&&strstr(output,"Seq: 3")&&erases==0);pass("reboot resumes nonvolatile log without erase");
    quiet=1;for(unsigned i=3;i<256;i++)sample();quiet=0;assert(programs==256&&erases==0);sample();assert(programs==257&&erases==1&&strstr(output,"Seq: 257"));pass("full-sector rollover, page bounds and erase sequence");
    corrupt=1;sample();assert(strstr(output,"readback mismatch"));unsigned p=programs;sample();assert(programs==p);pass("corrupt readback halts logger");
    corrupt=0;badid=1;lab_init();assert(strstr(output,"wrong JEDEC ID"));sample();assert(programs==p);pass("wrong JEDEC ID prevents write");
    printf("Model transactions: %u page programs, %u sector erase, %u reads.\n",programs,erases,reads);
    puts("RESULT: 6 checks passed (host peripheral model; no Proteus run).");return 0;
}
#elif LAB_ACTIVITY==3
static char display[2][17];static int four,half,high,highrs,old,ddram,missing;static unsigned transfers;
void io_cs(int v){(void)v;}
int io_spi(const uint8_t *a,uint8_t *b,size_t n){(void)a;(void)b;(void)n;return 0;}
static void lcd_byte(int val,int rs){
    if(!rs){if(val==1){memset(display[0],' ',16);memset(display[1],' ',16);display[0][16]=display[1][16]=0;ddram=0;}else if(val&0x80)ddram=val&0x7f;}
    else{if(ddram>=0&&ddram<16)display[0][ddram]=(char)val;else if(ddram>=64&&ddram<80)display[1][ddram-64]=(char)val;ddram++;}
}
int io_i2c(uint8_t addr,const uint8_t *d,size_t n){
    assert(addr==0x27&&n==3);if(missing)return 0;transfers++;
    assert((d[0]&4)==0&&(d[1]&4)==4&&(d[2]&4)==0&&(d[0]==d[2]));
    for(size_t i=0;i<n;i++){
        assert(!(d[i]&2));assert(d[i]&8);
        if((old&4)&&!(d[i]&4)){
            int nib=d[i]>>4,rs=d[i]&1;
            if(!four){if(nib==2&&!rs){four=1;half=0;}}
            else if(!half){high=nib;highrs=rs;half=1;}
            else{assert(highrs==rs);lcd_byte((high<<4)|nib,rs);half=0;}
        }old=d[i];
    }return 1;
}
static void show(void){printf("LCD |%-16s|\n    |%-16s|\n",display[0],display[1]);}
int main(void){
    puts("=== C / I2C: host PCF8574 + HD44780 model ===");lab_init();lab_step();show();
    assert(!strcmp(display[0],"RPM: 1450 RUN   ")&&!strcmp(display[1],"Temp: 42.8 C    "));pass("0x27 address, 4-bit initialization and both rows");
    now+=1000;lab_step();show();assert(!strcmp(display[0],"RPM: 1460 RUN   ")&&!strcmp(display[1],"Temp: 42.9 C    "));pass("periodic values update");
    quiet=1;for(int i=2;i<=6;i++){now+=1000;lab_step();}quiet=0;now+=1000;lab_step();show();assert(!strcmp(display[0],"RPM: 0 IDLE     "));pass("IDLE and trailing-space cleanup");
    missing=1;now+=1000;lab_step();assert(strstr(output,"LCD transfer failed"));now+=1000;lab_step();assert(strstr(output,"retry failed"));pass("missing expander NACK and retry");
    missing=0;four=0;half=0;old=0;now+=1000;lab_step();show();assert(strstr(output,"LCD recovered"));pass("reinitialization after reconnect");
    printf("Model transfers: %u expander writes.\n",transfers);puts("RESULT: 5 checks passed (host peripheral model; no Proteus run).");return 0;
}
#endif
