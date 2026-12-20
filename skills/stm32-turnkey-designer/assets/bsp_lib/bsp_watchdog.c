#include "bsp_watchdog.h"

const char *BSP_ResetCause_ReadAndClear(void) {
    const char *cause = "UNKNOWN";
    if (RCC_GetFlagStatus(RCC_FLAG_IWDGRST) != RESET) {
        cause = "IWDG(WATCHDOG)";
    } else if (RCC_GetFlagStatus(RCC_FLAG_WWDGRST) != RESET) {
        cause = "WWDG(WINDOW_WDG)";
    } else if (RCC_GetFlagStatus(RCC_FLAG_SFTRST) != RESET) {
        cause = "SOFTWARE";
    } else if (RCC_GetFlagStatus(RCC_FLAG_PORRST) != RESET) {
        cause = "POR/PDR(POWER)";
    } else if (RCC_GetFlagStatus(RCC_FLAG_LPWRRST) != RESET) {
        cause = "LOW_POWER";
    } else if (RCC_GetFlagStatus(RCC_FLAG_PINRST) != RESET) {
        cause = "NRST_PIN";
    }
    RCC_ClearFlag();
    return cause;
}

void BSP_IWDG_Init(uint16_t timeout_ms) {
    uint32_t reload;
    uint32_t guard;
    if (timeout_ms < 100U) { timeout_ms = 100U; }
    if (timeout_ms > 6500U) { timeout_ms = 6500U; }

    /* LSI ~40 kHz / 64 = 625 Hz (1.6 ms per tick) */
    reload = ((uint32_t)timeout_ms * 625U) / 1000U;
    if (reload > 4095U) { reload = 4095U; }
    if (reload < 1U) { reload = 1U; }

    IWDG_WriteAccessCmd(IWDG_WriteAccess_Enable);
    guard = 50000U;
    while ((IWDG_GetFlagStatus(IWDG_FLAG_PVU) != RESET) && (guard > 0U)) {
        guard--;
    }
    IWDG_SetPrescaler(IWDG_Prescaler_64);
    guard = 50000U;
    while ((IWDG_GetFlagStatus(IWDG_FLAG_RVU) != RESET) && (guard > 0U)) {
        guard--;
    }
    IWDG_SetReload((uint16_t)reload);
    IWDG_ReloadCounter();
    IWDG_Enable();
}

void BSP_IWDG_Feed(void) {
    IWDG_ReloadCounter();
}
