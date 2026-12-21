/* PCB55 autonomous I2C1 diagnostic: HSI16, PB8/PB9 AF4, PC8/PC9 held low.
 * This diagnostic never enables HSE. OLED init matches the previously tested SSD1306 driver.
 * Status is uncached-readable at 0x20000000; no C runtime initialization required.
 */
#include <stdint.h>
#define R(a) (*(volatile uint32_t *)(a))
#define RCC 0x40023800u
#define GB 0x40020400u
#define GC 0x40020800u
#define I2C 0x40005400u
typedef struct {
 uint32_t magic,version,stage,ms,cpuid,id,flash,reset_flags,hse,cr,cfgr,fault;
 uint32_t bus_pins,scan_count,address,ready,frames,error,nacks,sr1,sr2,scan_cycle,found_mask,scan_error_mask;
} Status;
#define S ((volatile Status *)0x20000000u)
void Reset_Handler(void);
void Fault_Handler(void);
void Tick_Handler(void);
__attribute__((section("RESET"),used)) const uintptr_t vectors[16]={
 0x20020000u,(uintptr_t)Reset_Handler,(uintptr_t)Fault_Handler,(uintptr_t)Fault_Handler,
 (uintptr_t)Fault_Handler,(uintptr_t)Fault_Handler,(uintptr_t)Fault_Handler,0,0,0,0,
 (uintptr_t)Fault_Handler,(uintptr_t)Fault_Handler,0,(uintptr_t)Fault_Handler,(uintptr_t)Tick_Handler};
void Fault_Handler(void){S->fault=R(0xE000ED28u);S->stage=0xBAD;for(;;){}}
void Tick_Handler(void){++S->ms;}
static void delay_ms(uint32_t n){uint32_t a=S->ms;while((uint32_t)(S->ms-a)<n){}}
static int wait_flag(uint32_t bit){
 uint32_t a=S->ms;
 for(;;){
  uint32_t sr=R(I2C+0x14);
  if(sr&0xF00u){S->sr1=sr;S->error=3;if(sr&0x400u)++S->nacks;return 0;}
  if(sr&bit)return 1;
  if((uint32_t)(S->ms-a)>20){S->sr1=sr;S->error=4;return 0;}
 }
}
static int tx(uint8_t address,const uint8_t *data,unsigned n){
 uint32_t a=S->ms;
 S->bus_pins=(R(GB+0x10)>>8)&3u;
 while(R(I2C+0x18)&2u){
  if((uint32_t)(S->ms-a)>20){S->error=1;S->sr1=R(I2C+0x14);S->sr2=R(I2C+0x18);return 0;}
 }
 R(I2C+0x14)&=~0xF00u;
 R(I2C)|=1u<<8;
 if(!wait_flag(1u))goto fail;
 R(I2C+0x10)=(uint32_t)address<<1;
 if(!wait_flag(2u))goto fail;
 (void)R(I2C+0x14);(void)R(I2C+0x18);
 for(unsigned i=0;i<n;++i){if(!wait_flag(0x80u))goto fail;R(I2C+0x10)=data[i];}
 if(n&&!wait_flag(4u))goto fail;
 R(I2C)|=1u<<9;
 a=S->ms;
 while(R(I2C+0x18)&2u){if((uint32_t)(S->ms-a)>20){S->error=5;return 0;}}
 return 1;
fail:
 R(I2C)|=1u<<9;R(I2C+0x14)&=~0xF00u;return 0;
}
static void init_i2c(void){
 R(RCC+0x30)|=6u;(void)R(RCC+0x30);
 R(GC+0x18)=0x03000000u; /* Set cold/warm gates low before enabling their outputs. */
 R(GC)=(R(GC)&~(15u<<16))|(5u<<16);
 R(GB+0x18)=0x300u;
 R(GB+4)|=0x300u;
 R(GB+8)=(R(GB+8)&~(15u<<16))|(5u<<16);
 R(GB+12)&=~(15u<<16);
 R(GB+0x24)=(R(GB+0x24)&~0xFFu)|0x44u;
 R(GB)=(R(GB)&~(15u<<16))|(10u<<16);
 R(RCC+0x40)|=1u<<21;(void)R(RCC+0x40);
 R(RCC+0x20)|=1u<<21;R(RCC+0x20)&=~(1u<<21);
 R(I2C)=0;R(I2C+4)=16;R(I2C+0x1C)=80;R(I2C+0x20)=17;R(I2C)=1;
}
static const uint8_t digits[10][5]={
 {0x3e,0x51,0x49,0x45,0x3e},{0,0x42,0x7f,0x40,0},{0x42,0x61,0x51,0x49,0x46},
 {0x21,0x41,0x45,0x4b,0x31},{0x18,0x14,0x12,0x7f,0x10},{0x27,0x45,0x45,0x45,0x39},
 {0x3c,0x4a,0x49,0x49,0x30},{1,0x71,9,5,3},{0x36,0x49,0x49,0x49,0x36},{6,0x49,0x49,0x29,0x1e}};
static const uint8_t letters[26][5]={
 {0x7e,9,9,9,0x7e},{0x7f,0x49,0x49,0x49,0x36},{0x3e,0x41,0x41,0x41,0x22},
 {0x7f,0x41,0x41,0x22,0x1c},{0x7f,0x49,0x49,0x49,0x41},{0x7f,9,9,9,1},
 {0x3e,0x41,0x49,0x49,0x7a},{0x7f,8,8,8,0x7f},{0,0x41,0x7f,0x41,0},
 {0x20,0x40,0x41,0x3f,1},{0x7f,8,0x14,0x22,0x41},{0x7f,0x40,0x40,0x40,0x40},
 {0x7f,2,0x0c,2,0x7f},{0x7f,4,8,0x10,0x7f},{0x3e,0x41,0x41,0x41,0x3e},
 {0x7f,9,9,9,6},{0x3e,0x41,0x51,0x21,0x5e},{0x7f,9,0x19,0x29,0x46},
 {0x46,0x49,0x49,0x49,0x31},{1,1,0x7f,1,1},{0x3f,0x40,0x40,0x40,0x3f},
 {0x1f,0x20,0x40,0x20,0x1f},{0x3f,0x40,0x38,0x40,0x3f},{0x63,0x14,8,0x14,0x63},
 {7,8,0x70,8,7},{0x61,0x51,0x49,0x45,0x43}};
static int row(unsigned page,const char *text){
 uint8_t pos[]={0,0x21,0,127,0x22,(uint8_t)page,(uint8_t)page};
 uint8_t data[129];for(unsigned i=0;i<129;++i)data[i]=0;data[0]=0x40;
 for(unsigned col=0;col<21&&text[col];++col){
  unsigned c=(unsigned char)text[col];const uint8_t *g=0;
  if(c>='A'&&c<='Z')g=letters[c-'A'];if(c>='0'&&c<='9')g=digits[c-'0'];
  if(g)for(unsigned i=0;i<5;++i)data[1+col*6+i]=g[i];
 }
 return tx((uint8_t)S->address,pos,sizeof(pos))&&tx((uint8_t)S->address,data,sizeof(data));
}
static int oled_init(void){
 static const uint8_t init[]={0,0xAE,0xD5,0x80,0xA8,0x3F,0xD3,0,0x40,0x8D,0x14,0x20,0,0xA1,0xC8,0xDA,0x12,0x81,0x7F,0xD9,0xF1,0xDB,0x40,0xA4,0xA6,0xAF};
 if(!tx((uint8_t)S->address,init,sizeof(init)))return 0;
 for(unsigned p=0;p<8;++p)if(!row(p,""))return 0;
 return row(0,"PCB55 OLED TEST")&&row(2,"HSI 16MHZ")&&row(3,"I2C1 PB8 PB9")&&row(6,"LIGHT OUTPUT OFF");
}

/* Address ACK only: no commands or register writes to sensors/RTC/EEPROM. */
static const uint8_t addresses[]={0x3c,0x3d,0x23,0x5c,0x44,0x45,0x68,0x50,0x51,0x52,0x53,0x54,0x55,0x56,0x57};
void Reset_Handler(void){
 __asm volatile("cpsid i");R(0xE000ED08u)=0x20001000u;
 for(unsigned i=0;i<sizeof(Status)/4;++i)((volatile uint32_t *)S)[i]=0;
 S->magic=0x55334F4Cu;S->version=3;S->stage=1;
 S->cpuid=R(0xE000ED00u);S->id=R(0xE0042000u);S->flash=*(volatile uint16_t *)0x1FFF7A22u;
 S->reset_flags=R(RCC+0x74);
 R(RCC)|=1;while(!(R(RCC)&2u)){}R(RCC+8)&=~3u;while(R(RCC+8)&12u){}R(RCC+8)=0;
 R(RCC)&=~((1u<<24)|(1u<<26)|(1u<<19)|(1u<<16));S->cr=R(RCC);S->cfgr=R(RCC+8);
 R(0xE000E014u)=15999;R(0xE000E018u)=0;R(0xE000E010u)=7;__asm volatile("cpsie i");
 init_i2c();delay_ms(200);S->stage=2;
 for(;;){
  uint32_t found=0,errors=0;
  for(unsigned i=0;i<sizeof(addresses);++i){
   S->error=0;S->sr1=0;
   if(tx(addresses[i],0,0))found|=1u<<i;
   else if(S->error!=3u || (S->sr1&0xB00u))errors|=1u<<i;
  }
  S->found_mask=found;S->scan_error_mask=errors;++S->scan_cycle;
  S->scan_count=S->scan_cycle;
  unsigned oled=(found&1u)?0x3cu:((found&2u)?0x3du:0u);
  if(oled!=S->address){S->address=oled;S->ready=0;}
  if(S->address&&!S->ready)S->ready=(uint32_t)oled_init();
  S->stage=S->ready?3u:2u;
  if(S->ready){
   int ok=row(1,"I2C DEVICE SCAN");
   ok=ok&&row(2,(found&12u)?"BH1750 ACK":"BH1750 NO ACK");
   ok=ok&&row(3,(found&48u)?"SHT30 ACK":"SHT30 NO ACK");
   ok=ok&&row(4,(found&64u)?"RTC ACK":"RTC NO ACK");
   ok=ok&&row(5,(found&0x7f80u)?"EEPROM ACK":"EEPROM NO ACK");
   if(ok)++S->frames;else S->ready=0;
  }
  S->bus_pins=(R(GB+0x10)>>8)&3u;
  S->sr1=R(I2C+0x14);S->sr2=R(I2C+0x18);
  delay_ms(1000);
 }
}
