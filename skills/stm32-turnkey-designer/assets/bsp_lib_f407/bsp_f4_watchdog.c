#include "bsp_f4_watchdog.h"

const char *BSP_ResetCause_ReadAndClear(void) {
    uint32_t csr = RCC->CSR;
    const char *cause = "UNKNOWN";
    if ((csr & (1UL << 29)) != 0U) {
        cause = "IWDG(WATCHDOG)";
    } else if ((csr & (1UL << 30)) != 0U) {
        cause = "WWDG(WINDOW_WDG)";
    } else if ((csr & (1UL << 28)) != 0U) {
        cause = "SOFTWARE";
    } else if ((csr & (1UL << 27)) != 0U) {
        cause = "POR/PDR(POWER)";
    } else if ((csr & (1UL << 25)) != 0U) {
        cause = "BOR(BROWNOUT)";
    } else if ((csr & (1UL << 31)) != 0U) {
        cause = "LOW_POWER";
    } else if ((csr & (1UL << 26)) != 0U) {
        cause = "NRST_PIN";
    }
    RCC->CSR |= (1UL << 24); /* RMVF: clear reset flags */
    return cause;
}

void BSP_IWDG_Init(uint16_t timeout_ms) {
    uint32_t reload;
    uint32_t guard;
    if (timeout_ms < 100U) { timeout_ms = 100U; }
    if (timeout_ms > 8000U) { timeout_ms = 8000U; }

    /* STM32F4 LSI ~32 kHz / 64 = 500 Hz (2 ms per tick) */
    reload = (uint32_t)(timeout_ms / 2U);
    if (reload > 4095U) { reload = 4095U; }
    if (reload < 1U) { reload = 1U; }

    IWDG->KR = 0x5555U; /* Enable register write access */
    guard = 50000U;
    while (((IWDG->SR & 0x01U) != 0U) && (guard > 0U)) { guard--; }
    IWDG->PR = 0x04U;   /* Prescaler /64 */
    guard = 50000U;
    while (((IWDG->SR & 0x02U) != 0U) && (guard > 0U)) { guard--; }
    IWDG->RLR = reload;
    IWDG->KR = 0xAAAAU; /* Reload */
    IWDG->KR = 0xCCCCU; /* Start IWDG */
}

void BSP_IWDG_Feed(void) {
    IWDG->KR = 0xAAAAU;
}
