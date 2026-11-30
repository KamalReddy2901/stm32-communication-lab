/* Standalone STM32F446RE backend (not ST HAL). HSI=16 MHz; no external
 * libraries. Built for direct loading in a simulator that supports F446RE.
 * The identical lab.c application is used by the HAL project and host tests. */
#include "lab_config.h"
#include "lab_io.h"
#define R(a) (*(volatile uint32_t *)(uintptr_t)(a))
#define RCC 0x40023800u
#define A 0x40020000u
#define B 0x40020400u
#define U 0x40011000u
#define S 0x40013000u
#define I 0x40005400u
static volatile uint32_t ticks;
static volatile uint8_t ring[128];static volatile unsigned head,tail;
void SysTick_Handler(void){ticks++;}
void USART1_IRQHandler(void){
    uint32_t s=R(U); if(s&((1u<<5)|15u)){uint8_t b=(uint8_t)R(U+4);if(s&(1u<<5)){unsigned n=(head+1)&127;if(n!=tail){ring[head]=b;head=n;}}}
}
uint32_t io_now(void){return ticks;}
void io_delay(uint32_t n){uint32_t t=ticks;while(ticks-t<n){} }
static int wait_set(uint32_t a,uint32_t mask,uint32_t timeout){uint32_t t=ticks;while((R(a)&mask)!=mask){if(ticks-t>=timeout)return 0;}return 1;}
static int wait_clear(uint32_t a,uint32_t mask,uint32_t timeout){uint32_t t=ticks;while(R(a)&mask){if(ticks-t>=timeout)return 0;}return 1;}
static void pin(uint32_t port,unsigned n,unsigned mode,unsigned af,int od,int pull){
    unsigned sh=n*2; R(port)=(R(port)&~(3u<<sh))|(mode<<sh);
    R(port+4)=(R(port+4)&~(1u<<n))|((uint32_t)od<<n);
    R(port+8)=(R(port+8)&~(3u<<sh))|(2u<<sh);
    R(port+12)=(R(port+12)&~(3u<<sh))|((uint32_t)pull<<sh);
    uint32_t afr=port+0x20u+4u*(n/8);sh=(n%8)*4;R(afr)=(R(afr)&~(15u<<sh))|(af<<sh);
}
void io_init(void){
    R(RCC)|=1u;while(!(R(RCC)&2u)){};R(RCC+8)=0;while(R(RCC+8)&12u){};
    R(RCC+0x30)|=3u;R(RCC+0x44)|=1u<<4;(void)R(RCC+0x44);
    pin(A,9,2,7,0,1);pin(A,10,2,7,0,1);
    R(U+0x0c)=0;R(U+0x10)=0;R(U+0x14)=0;R(U+8)=139;R(U+0x0c)=(1u<<13)|(1u<<5)|(1u<<3)|(1u<<2);
    R(0xe000ed08)=0x08000000;R(0xe000e104)=1u<<(37-32);
    R(0xe000e014)=15999;R(0xe000e018)=0;R(0xe000e010)=7;
#if LAB_ACTIVITY==1
    R(A+0x18)=1u<<(5+16);pin(A,5,1,0,0,0);
#elif LAB_ACTIVITY==2
    R(RCC+0x44)|=1u<<12;(void)R(RCC+0x44);
    R(A+0x18)=1u<<4;pin(A,4,1,0,0,0);pin(A,5,2,5,0,0);pin(A,6,2,5,0,0);pin(A,7,2,5,0,0);
    R(S)=0;R(S+4)=0;R(S)=(1u<<9)|(1u<<8)|(1u<<6)|(1u<<3)|(1u<<2); /* software NSS, /4, master */
#elif LAB_ACTIVITY==3
    R(RCC+0x40)|=1u<<21;(void)R(RCC+0x40);
    pin(B,6,2,4,1,0);pin(B,7,2,4,1,0);
    R(I)=1u<<15;R(I)=0;R(I+4)=16;R(I+8)=1u<<14;R(I+0x1c)=80;R(I+0x20)=17;R(I)=1;
#endif
}
int io_rx(void){if(head==tail)return -1;unsigned p=tail;int c=ring[p];tail=(p+1)&127;return c;}
void io_tx(const char *s){while(*s){if(!wait_set(U,1u<<7,100))return;R(U+4)=(uint8_t)*s++;} (void)wait_set(U,1u<<6,100);}
void io_led(int on){
#if LAB_ACTIVITY==1
    R(A+0x18)=1u<<(on?5:21);
#else
    (void)on;
#endif
}
void io_cs(int selected){
#if LAB_ACTIVITY==2
    R(A+0x18)=1u<<(selected?20:4);
#else
    (void)selected;
#endif
}
int io_spi(const uint8_t *tx,uint8_t *rx,size_t n){
#if LAB_ACTIVITY==2
    for(size_t j=0;j<n;j++){
        if(!wait_set(S+8,2,100))return 0;
        *(volatile uint8_t *)(uintptr_t)(S+12)=tx?tx[j]:0xff;
        if(!wait_set(S+8,1,100))return 0;
        uint8_t d=*(volatile uint8_t *)(uintptr_t)(S+12);if(rx)rx[j]=d;
    }
    return wait_clear(S+8,1u<<7,100);
#else
    (void)tx;(void)rx;(void)n;return 0;
#endif
}
#if LAB_ACTIVITY==3
static int iwait(uint32_t mask){uint32_t t=ticks;for(;;){uint32_t s=R(I+0x14);if(s&0x0f00u)return 0;if((s&mask)==mask)return 1;if(ticks-t>=100)return 0;}}
#endif
int io_i2c(uint8_t addr7,const uint8_t *data,size_t n){
#if LAB_ACTIVITY==3
    if(!wait_clear(I+0x18,2,100))return 0;
    R(I)|=1u<<8;if(!iwait(1))goto error;
    R(I+0x10)=(uint32_t)addr7<<1;if(!iwait(2))goto error;
    (void)R(I+0x14);(void)R(I+0x18);
    for(size_t j=0;j<n;j++){if(!iwait(1u<<7))goto error;R(I+0x10)=data[j];}
    if(n&&!iwait(1u<<2))goto error;
    R(I)|=1u<<9;return 1;
error:
    R(I)|=1u<<9;R(I+0x14)&=~0x0f00u;return 0;
#else
    (void)addr7;(void)data;(void)n;return 0;
#endif
}
