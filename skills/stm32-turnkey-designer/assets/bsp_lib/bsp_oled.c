#include "bsp_oled.h"
#include "bsp_i2c_soft.h"
#include "bsp_systick.h"

/* 128x64 monochrome framebuffer (8 pages x 128 bytes) */
static uint8_t s_oled_buf[8][128];

/* Compact 5x7 ASCII font table for digits, uppercase, space and punctuation */
static const uint8_t s_font_digits[10][5] = {
    {0x3E, 0x51, 0x49, 0x45, 0x3E}, /* 0 */
    {0x00, 0x42, 0x7F, 0x40, 0x00}, /* 1 */
    {0x42, 0x61, 0x51, 0x49, 0x46}, /* 2 */
    {0x21, 0x41, 0x45, 0x4B, 0x31}, /* 3 */
    {0x18, 0x14, 0x12, 0x7F, 0x10}, /* 4 */
    {0x27, 0x45, 0x45, 0x45, 0x39}, /* 5 */
    {0x3C, 0x4A, 0x49, 0x49, 0x30}, /* 6 */
    {0x01, 0x71, 0x09, 0x05, 0x03}, /* 7 */
    {0x36, 0x49, 0x49, 0x49, 0x36}, /* 8 */
    {0x06, 0x49, 0x49, 0x29, 0x1E}, /* 9 */
};

static const uint8_t s_font_alpha[26][5] = {
    {0x7E, 0x11, 0x11, 0x11, 0x7E}, /* A */
    {0x7F, 0x49, 0x49, 0x49, 0x36}, /* B */
    {0x3E, 0x41, 0x41, 0x41, 0x22}, /* C */
    {0x7F, 0x41, 0x41, 0x22, 0x1C}, /* D */
    {0x7F, 0x49, 0x49, 0x49, 0x41}, /* E */
    {0x7F, 0x09, 0x09, 0x09, 0x01}, /* F */
    {0x3E, 0x41, 0x49, 0x49, 0x7A}, /* G */
    {0x7F, 0x08, 0x08, 0x08, 0x7F}, /* H */
    {0x00, 0x41, 0x7F, 0x41, 0x00}, /* I */
    {0x20, 0x40, 0x41, 0x3F, 0x01}, /* J */
    {0x7F, 0x08, 0x14, 0x22, 0x41}, /* K */
    {0x7F, 0x40, 0x40, 0x40, 0x40}, /* L */
    {0x7F, 0x02, 0x0C, 0x02, 0x7F}, /* M */
    {0x7F, 0x04, 0x08, 0x10, 0x7F}, /* N */
    {0x3E, 0x41, 0x41, 0x41, 0x3E}, /* O */
    {0x7F, 0x09, 0x09, 0x09, 0x06}, /* P */
    {0x3E, 0x41, 0x51, 0x21, 0x5E}, /* Q */
    {0x7F, 0x09, 0x19, 0x29, 0x46}, /* R */
    {0x46, 0x49, 0x49, 0x49, 0x31}, /* S */
    {0x01, 0x01, 0x7F, 0x01, 0x01}, /* T */
    {0x3F, 0x40, 0x40, 0x40, 0x3F}, /* U */
    {0x1F, 0x20, 0x40, 0x20, 0x1F}, /* V */
    {0x3F, 0x40, 0x38, 0x40, 0x3F}, /* W */
    {0x63, 0x14, 0x08, 0x14, 0x63}, /* X */
    {0x07, 0x08, 0x70, 0x08, 0x07}, /* Y */
    {0x61, 0x51, 0x49, 0x45, 0x43}, /* Z */
};

static const uint8_t *get_glyph(char ch) {
    static const uint8_t g_space[5]  = {0x00, 0x00, 0x00, 0x00, 0x00};
    static const uint8_t g_colon[5]  = {0x00, 0x36, 0x36, 0x00, 0x00};
    static const uint8_t g_dash[5]   = {0x08, 0x08, 0x08, 0x08, 0x08};
    static const uint8_t g_dot[5]    = {0x00, 0x60, 0x60, 0x00, 0x00};
    static const uint8_t g_eq[5]     = {0x14, 0x14, 0x14, 0x14, 0x14};
    static const uint8_t g_pct[5]    = {0x23, 0x13, 0x08, 0x64, 0x62};
    static const uint8_t g_slash[5]  = {0x20, 0x10, 0x08, 0x04, 0x02};
    static const uint8_t g_plus[5]   = {0x08, 0x08, 0x3E, 0x08, 0x08};
    static const uint8_t g_bang[5]   = {0x00, 0x00, 0x5F, 0x00, 0x00};
    static const uint8_t g_quest[5]  = {0x02, 0x01, 0x51, 0x09, 0x06};
    static const uint8_t g_gt[5]     = {0x41, 0x22, 0x14, 0x08, 0x00};
    static const uint8_t g_lt[5]     = {0x08, 0x14, 0x22, 0x41, 0x00};
    static const uint8_t g_lparen[5] = {0x00, 0x1C, 0x22, 0x41, 0x00};
    static const uint8_t g_rparen[5] = {0x00, 0x41, 0x22, 0x1C, 0x00};
    static const uint8_t g_comma[5]  = {0x00, 0x50, 0x30, 0x00, 0x00};
    static const uint8_t g_under[5]  = {0x40, 0x40, 0x40, 0x40, 0x40};
    static const uint8_t g_hash[5]   = {0x14, 0x7F, 0x14, 0x7F, 0x14};
    static const uint8_t g_star[5]   = {0x14, 0x08, 0x3E, 0x08, 0x14};
    if (ch >= '0' && ch <= '9') { return s_font_digits[ch - '0']; }
    if (ch >= 'A' && ch <= 'Z') { return s_font_alpha[ch - 'A']; }
    if (ch >= 'a' && ch <= 'z') { return s_font_alpha[ch - 'a']; }
    if (ch == ':') { return g_colon; }
    if (ch == '-') { return g_dash; }
    if (ch == '.') { return g_dot; }
    if (ch == '=') { return g_eq; }
    if (ch == '%') { return g_pct; }
    if (ch == '/') { return g_slash; }
    if (ch == '+') { return g_plus; }
    if (ch == '!') { return g_bang; }
    if (ch == '?') { return g_quest; }
    if (ch == '>') { return g_gt; }
    if (ch == '<') { return g_lt; }
    if (ch == '(') { return g_lparen; }
    if (ch == ')') { return g_rparen; }
    if (ch == ',') { return g_comma; }
    if (ch == '_') { return g_under; }
    if (ch == '#') { return g_hash; }
    if (ch == '*') { return g_star; }
    return g_space;
}

static void oled_cmd(uint8_t c) {
    BSP_I2C_WriteReg(OLED_I2C_ADDR, 0x00U, c);
}

void BSP_OLED_Init(void) {
    static const uint8_t init_seq[] = {
        0xAE, 0xD5, 0x80, 0xA8, 0x3F, 0xD3, 0x00, 0x40,
        0x8D, 0x14, 0x20, 0x00, 0xA1, 0xC8, 0xDA, 0x12,
        0x81, 0xCF, 0xD9, 0xF1, 0xDB, 0x40, 0xA4, 0xA6, 0xAF
    };
    uint8_t i;
    BSP_DelayMs(20U);
    for (i = 0U; i < sizeof(init_seq); i++) {
        oled_cmd(init_seq[i]);
    }
    BSP_OLED_Clear();
    BSP_OLED_Flush();
}

void BSP_OLED_Clear(void) {
    uint8_t p, x;
    for (p = 0U; p < 8U; p++) {
        for (x = 0U; x < 128U; x++) {
            s_oled_buf[p][x] = 0U;
        }
    }
}

void BSP_OLED_ShowChar(uint8_t row, uint8_t col, char ch) {
    uint8_t i;
    uint16_t x;
    const uint8_t *g;
    if (row >= 8U || col >= 21U) {
        return;
    }
    x = (uint16_t)(col * 6U);
    g = get_glyph(ch);
    for (i = 0U; i < 5U; i++) {
        s_oled_buf[row][x + i] = g[i];
    }
    s_oled_buf[row][x + 5U] = 0U;
}

void BSP_OLED_ShowStr(uint8_t row, uint8_t col, const char *str) {
    while (*str != '\0' && col < 21U) {
        BSP_OLED_ShowChar(row, col++, *str++);
    }
}

void BSP_OLED_ShowUint(uint8_t row, uint8_t col, uint32_t val, uint8_t digits) {
    uint8_t i;
    for (i = 0U; i < digits; i++) {
        uint8_t pos = (uint8_t)(digits - 1U - i);
        char ch = (char)('0' + (val % 10U));
        BSP_OLED_ShowChar(row, (uint8_t)(col + pos), ch);
        val /= 10U;
    }
}

void BSP_OLED_Flush(void) {
    uint8_t p, x;
    for (p = 0U; p < 8U; p++) {
        oled_cmd((uint8_t)(0xB0U + p));
        oled_cmd(0x00U);
        oled_cmd(0x10U);
        BSP_I2C_Start();
        BSP_I2C_WriteByte((uint8_t)(OLED_I2C_ADDR << 1));
        BSP_I2C_WriteByte(0x40U);
        for (x = 0U; x < 128U; x++) {
            BSP_I2C_WriteByte(s_oled_buf[p][x]);
        }
        BSP_I2C_Stop();
    }
}
