#include "bsp_selftest.h"
#include "board_pins.h"
#include "bsp_uart.h"
#include "bsp_watchdog.h"

#ifdef I2C1_SCL_PIN
#include "bsp_i2c_soft.h"

static void send_hex2(uint8_t v) {
    static const char hx[] = "0123456789ABCDEF";
    BSP_UART1_SendByte((uint8_t)hx[(v >> 4) & 0x0FU]);
    BSP_UART1_SendByte((uint8_t)hx[v & 0x0FU]);
}
#endif

static void scan_i2c_bus(void) {
#ifdef I2C1_SCL_PIN
    uint8_t addr;
    uint8_t found = 0U;
    BSP_UART1_SendStr("[POST] I2C1 scan:");
    for (addr = 0x08U; addr <= 0x77U; addr++) {
        if (BSP_I2C_Probe(addr)) {
            BSP_UART1_SendStr(" 0x");
            send_hex2(addr);
            found++;
        }
    }
    if (found == 0U) {
        BSP_UART1_SendStr(" NONE (check SCL/SDA wiring & pull-ups!)");
    }
    BSP_UART1_SendStr("\r\n");
#else
    BSP_UART1_SendStr("[POST] I2C1 not enabled in this build.\r\n");
#endif
}

void BSP_SelfTest_RunPOST(const char *app_name, uint8_t scan_i2c) {
    BSP_UART1_SendStr("\r\n====================================\r\n");
    BSP_UART1_SendStr("[POST] App: ");
    BSP_UART1_SendStr(app_name);
    BSP_UART1_SendStr("\r\n[POST] SYSCLK: ");
    BSP_UART1_SendUint(SystemCoreClock / 1000000U);
    BSP_UART1_SendStr(" MHz\r\n[POST] Reset cause: ");
    BSP_UART1_SendStr(BSP_ResetCause_ReadAndClear());
    BSP_UART1_SendStr("\r\n");
    if (scan_i2c != 0U) {
        scan_i2c_bus();
    }
    BSP_UART1_SendStr("[POST] CLI ready: '?' help, 'i' scan I2C, '0' safe stop\r\n");
    BSP_UART1_SendStr("====================================\r\n");
}

void BSP_SelfTest_PollCLI(void (*estop_cb)(void)) {
    uint8_t ch;
    if (!BSP_UART1_ReadByte(&ch)) {
        return;
    }
    if (ch == '?') {
        BSP_UART1_SendStr("[CLI] ?=help, i=scan I2C, 0=emergency safe-off\r\n");
    } else if (ch == 'i' || ch == 'I') {
        scan_i2c_bus();
    } else if (ch == '0') {
        if (estop_cb != 0) {
            estop_cb();
        }
        BSP_UART1_SendStr("[CLI] SAFE OFF executed.\r\n");
    }
}
