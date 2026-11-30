#include <stdint.h>
#include <stddef.h>
extern uint32_t _estack,_sidata,_sdata,_edata,_sbss,_ebss;
extern int main(void);
extern void SysTick_Handler(void),USART1_IRQHandler(void);
void Default_Handler(void){for(;;){}}
void Reset_Handler(void){uint32_t *p=&_sdata,*s=&_sidata;while(p<&_edata)*p++=*s++;for(p=&_sbss;p<&_ebss;)*p++=0;main();for(;;){}}
__attribute__((section(".isr_vector"),used)) const uintptr_t vectors[113]={
    [0]=(uintptr_t)&_estack,[1]=(uintptr_t)Reset_Handler,
    [2 ... 6]=(uintptr_t)Default_Handler,[11 ... 12]=(uintptr_t)Default_Handler,[14]=(uintptr_t)Default_Handler,[15]=(uintptr_t)SysTick_Handler,
    [16 ... 52]=(uintptr_t)Default_Handler,[53]=(uintptr_t)USART1_IRQHandler,[54 ... 112]=(uintptr_t)Default_Handler
};
void *memset(void *p,int c,size_t n){unsigned char *d=p;while(n--)*d++=(unsigned char)c;return p;}
void *memcpy(void *p,const void *s,size_t n){unsigned char *d=p;const unsigned char *a=s;while(n--)*d++=*a++;return p;}
void __aeabi_memclr(void *p,size_t n){memset(p,0,n);}
void __aeabi_memclr4(void *p,size_t n){memset(p,0,n);}
void __aeabi_memcpy(void *p,const void *s,size_t n){memcpy(p,s,n);}
void __aeabi_memcpy4(void *p,const void *s,size_t n){memcpy(p,s,n);}
