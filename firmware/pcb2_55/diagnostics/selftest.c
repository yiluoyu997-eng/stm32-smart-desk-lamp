/* PCB55 first bring-up: no external GPIO outputs, HSI system clock.
 * RCC definitions: ST RM0383. HSERDY is a readiness check, not accuracy measurement.
 * No C runtime or initialized writable data is required.
 */
#include <stdint.h>
#define REG32(a) (*(volatile uint32_t *)(a))
#define RCC_CR REG32(0x40023800u)
#define RCC_CFGR REG32(0x40023808u)
#define SYST_CSR REG32(0xE000E010u)
#define SYST_RVR REG32(0xE000E014u)
#define SYST_CVR REG32(0xE000E018u)
typedef struct {
    uint32_t magic, version, stage, milliseconds;
    uint32_t cpuid, device_id, flash_kb, reset_flags;
    uint32_t hse_ready, rcc_cr, rcc_cfgr, fault;
} Status;
#define STATUS ((volatile Status *)0x20000000u)
void Reset_Handler(void);
void Fault_Handler(void);
__attribute__((section("RESET"), used))
const uintptr_t vectors[16] = {
    0x20020000u, (uintptr_t)Reset_Handler,
    (uintptr_t)Fault_Handler, (uintptr_t)Fault_Handler,
    (uintptr_t)Fault_Handler, (uintptr_t)Fault_Handler,
    (uintptr_t)Fault_Handler, 0, 0, 0, 0,
    (uintptr_t)Fault_Handler, (uintptr_t)Fault_Handler, 0,
    (uintptr_t)Fault_Handler, (uintptr_t)Fault_Handler
};
void Fault_Handler(void) {
    STATUS->fault = REG32(0xE000ED28u);
    STATUS->stage = 0xBADu;
    for (;;) { __asm volatile ("nop"); }
}
void Reset_Handler(void) {
    __asm volatile ("cpsid i");
    REG32(0xE000ED08u) = 0x08000000u;
    for (unsigned i = 0; i < sizeof(Status)/4u; ++i)
        ((volatile uint32_t *)STATUS)[i] = 0;
    STATUS->magic = 0x55335431u;
    STATUS->version = 1;
    STATUS->stage = 1;
    STATUS->cpuid = REG32(0xE000ED00u);
    STATUS->device_id = REG32(0xE0042000u);
    STATUS->flash_kb = *(volatile uint16_t *)0x1FFF7A22u;
    STATUS->reset_flags = REG32(0x40023874u);
    RCC_CR |= 1u;
    while (!(RCC_CR & 2u)) { }
    RCC_CFGR &= ~3u;
    while (RCC_CFGR & 12u) { }
    RCC_CFGR = 0; /* HSI SYSCLK, AHB/APB undivided, no MCO. */
    RCC_CR &= ~((1u << 24) | (1u << 26) | (1u << 19) | (1u << 16));
    while (RCC_CR & (1u << 17)) { }
    RCC_CR &= ~(1u << 18); /* Crystal mode, not external-clock bypass. */
    SYST_RVR = 15999u; /* Nominal 1 ms at HSI 16 MHz. */
    SYST_CVR = 0;
    SYST_CSR = 5u; /* CPU clock, enabled, no interrupt. */
    RCC_CR |= 1u << 16;
    STATUS->stage = 2;
    for (unsigned elapsed = 0; elapsed < 2000u; ++elapsed) {
        if (RCC_CR & (1u << 17)) { STATUS->hse_ready = 1; break; }
        while (!(SYST_CSR & (1u << 16))) { }
    }
    STATUS->stage = 3;
    for (;;) {
        if (SYST_CSR & (1u << 16)) { ++STATUS->milliseconds; }
        STATUS->rcc_cr = RCC_CR;
        STATUS->rcc_cfgr = RCC_CFGR;
    }
}
