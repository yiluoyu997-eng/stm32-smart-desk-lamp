from pathlib import Path
root=Path(__file__).resolve().parent
source=(root/'oled_diag.c').read_text(encoding='utf-8')
prefix=source[:source.index('void Reset_Handler(void){')]
prefix=prefix.replace('nacks,sr1,sr2;', 'nacks,sr1,sr2,scan_cycle,found_mask,scan_error_mask;')
entry=r'''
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
'''
(root/'ram_i2c_scan.c').write_text(prefix+entry,encoding='utf-8')
(root/'ram_i2c_scan.sct').write_text('''LR_RAM 0x20001000 0xC000 {
 ER_RAM 0x20001000 0xC000 {
  ram_i2c_scan.o (RESET, +First)
  .ANY (+RO)
 }
 RW_RAM 0x2000E000 0x2000 {
  .ANY (+RW +ZI)
 }
}
''',encoding='utf-8')
print('RAM scanner source prepared; LED outputs held low; sensors receive address probes only.')
