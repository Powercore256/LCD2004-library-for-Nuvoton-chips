#include "MS51_16K.h"
#include "lcd2004_i2c.h"

// -----------------------------------------------------------------------------
// Hàm Delay nội bộ thay thế cho Timer0_Delay (Giúp giảm Flash, loại bỏ delay.c)
// -----------------------------------------------------------------------------
static void LCD_Delay_us(unsigned int us)
{
    unsigned int i;
    while (us--)
    {
        for (i = 0; i < 2; i++); /* Delay xấp xỉ vài us ở 16MHz/24MHz */
    }
}

static void LCD_Delay_ms(unsigned int ms)
{
    unsigned int i, j;
    for (i = 0; i < ms; i++)
    {
        for (j = 0; j < 800; j++); /* Delay xấp xỉ 1ms ở 16MHz/24MHz */
    }
}

// -----------------------------------------------------------------------------
// Bit Control PCF8574 & Bảng Địa Chỉ HD44780
// -----------------------------------------------------------------------------
#define BIT_BACKLIGHT   0x08    // P3
#define BIT_ENABLE      0x04    // P2
#define BIT_RS          0x01    // P0

#define LCD_ROW0        0x80
#define LCD_ROW1        0xC0
#define LCD_ROW2        0x94
#define LCD_ROW3        0xD4

#define I2STAT_START    0x08
#define I2STAT_SLAW_ACK 0x18
#define I2STAT_DATA_ACK 0x28

// -----------------------------------------------------------------------------
// Biến Trạng Thái Nội Bộ (State Memory)
// -----------------------------------------------------------------------------
static unsigned char _lcd_backlight_mask = BIT_BACKLIGHT;
static unsigned char _lcd_control_mask   = 0x0C; // Mặc định: Display ON, Cursor OFF, Blink OFF

// -----------------------------------------------------------------------------
// Tầng Giao Tiếp Low-Level (Encapsulation)
// -----------------------------------------------------------------------------
static unsigned char LCD_I2C_WriteByte(unsigned char dat)
{
    unsigned char timeout;

    set_I2CON_STA; clr_I2CON_SI;
    timeout = 200;
    while (!(I2CON & SET_BIT3) && --timeout);
    if (!timeout || I2STAT != I2STAT_START) goto I2C_ERR;
    clr_I2CON_STA;

    I2DAT = LCD_I2C_ADDR; clr_I2CON_SI;
    timeout = 200;
    while (!(I2CON & SET_BIT3) && --timeout);
    if (!timeout || I2STAT != I2STAT_SLAW_ACK) goto I2C_ERR;

    I2DAT = dat; clr_I2CON_SI;
    timeout = 200;
    while (!(I2CON & SET_BIT3) && --timeout);
    if (!timeout || I2STAT != I2STAT_DATA_ACK) goto I2C_ERR;

    set_I2CON_STO; clr_I2CON_SI;
    timeout = 200;
    while ((I2CON & SET_BIT4) && --timeout);
    return 0;

I2C_ERR:
    set_I2CON_STO; clr_I2CON_SI;
    timeout = 200;
    while ((I2CON & SET_BIT4) && --timeout);
    return 1;
}

static unsigned char LCD_Write_Nibble(unsigned char nibble, unsigned char mode)
{
    unsigned char data_pcf = (nibble & 0xF0) | mode | _lcd_backlight_mask;

    if (LCD_I2C_WriteByte(data_pcf | BIT_ENABLE) != 0) return 1;
    LCD_Delay_us(100);

    if (LCD_I2C_WriteByte(data_pcf & ~BIT_ENABLE) != 0) return 1;
    LCD_Delay_us(100);

    return 0;
}

static unsigned char LCD_SendCmd(unsigned char cmd)
{
    if (LCD_Write_Nibble(cmd & 0xF0, 0x00) != 0) return 1;
    if (LCD_Write_Nibble((cmd << 4) & 0xF0, 0x00) != 0) return 1;

    if (cmd == 0x01 || cmd == 0x02)
        LCD_Delay_ms(2);

    return 0;
}

static unsigned char LCD_SendData(unsigned char dat)
{
    if (LCD_Write_Nibble(dat & 0xF0, BIT_RS) != 0) return 1;
    if (LCD_Write_Nibble((dat << 4) & 0xF0, BIT_RS) != 0) return 1;
    return 0;
}

static void LCD_ApplyControl(void)
{
    LCD_SendCmd(_lcd_control_mask);
}

// -----------------------------------------------------------------------------
// Khởi Tạo & Thao Tác Cơ Bản
// -----------------------------------------------------------------------------
unsigned char LCD_Init(void)
{
    _lcd_backlight_mask = BIT_BACKLIGHT;
    _lcd_control_mask   = 0x0C;

    LCD_Delay_ms(50);

    if (LCD_Write_Nibble(0x30, 0x00) != 0) return 1;
    LCD_Delay_ms(5);

    if (LCD_Write_Nibble(0x30, 0x00) != 0) return 1;
    LCD_Delay_ms(1);

    if (LCD_Write_Nibble(0x30, 0x00) != 0) return 1;
    if (LCD_Write_Nibble(0x20, 0x00) != 0) return 1;
    LCD_Delay_ms(1);

    if (LCD_SendCmd(0x28) != 0) return 1;
    if (LCD_SendCmd(_lcd_control_mask) != 0) return 1;
    if (LCD_SendCmd(0x06) != 0) return 1;
    if (LCD_Clear() != 0) return 1;

    return 0;
}

unsigned char LCD_Clear(void)
{
    return LCD_SendCmd(0x01);
}

void LCD_SetCursor(unsigned char row, unsigned char col)
{
    unsigned char addr;

    if (row >= LCD_ROWS) return;
    if (col >= LCD_COLS) col = LCD_COLS - 1;

    switch (row)
    {
        case LCD_LINE2: addr = LCD_ROW1 + col; break;
        case LCD_LINE3: addr = LCD_ROW2 + col; break;
        case LCD_LINE4: addr = LCD_ROW3 + col; break;
        default:        addr = LCD_ROW0 + col; break;
    }
    LCD_SendCmd(addr);
}

void LCD_SendChar(char c)
{
    LCD_SendData((unsigned char)c);
}

void LCD_SendString(const char *str)
{
    while (*str) LCD_SendData((unsigned char)*str++);
}

// -----------------------------------------------------------------------------
// In Số & Chuỗi
// -----------------------------------------------------------------------------
void LCD_PrintNum(unsigned int num)
{
    unsigned char digits[LCD_NUM_BUF_SIZE];
    signed char i = 0;

    if (num == 0) { LCD_SendChar('0'); return; }

    while (num > 0)
    {
        digits[i++] = (unsigned char)(num % 10) + '0';
        num /= 10;
    }
    while (--i >= 0) LCD_SendChar(digits[i]);
}

void LCD_PrintSigned(int num)
{
    if (num < 0) { LCD_SendChar('-'); num = -num; }
    LCD_PrintNum((unsigned int)num);
}

void LCD_PrintHex(unsigned int num)
{
    unsigned char nibble;
    signed char i;

    LCD_SendString("0x");
    for (i = 3; i >= 0; i--)
    {
        nibble = (unsigned char)((num >> (i * 4)) & 0x0F);
        LCD_SendChar(nibble < 10 ? nibble + '0' : nibble - 10 + 'A');
    }
}

// Thuật toán chuẩn hóa - Bảo toàn số 0 đệm phần thập phân
void LCD_PrintFloat(float num, unsigned char decimals)
{
    long int_part;
    unsigned long frac_part;
    unsigned char i;
    unsigned long multiplier = 1;

    if (num < 0.0f) { LCD_SendChar('-'); num = -num; }

    int_part = (long)num;
    LCD_PrintNum((unsigned int)int_part);

    if (decimals > 0)
    {
        LCD_SendChar('.');
        for (i = 0; i < decimals; i++) multiplier *= 10;
        frac_part = (unsigned long)((num - (float)int_part) * (float)multiplier + 0.5f);

        for (i = decimals; i > 0; i--)
        {
            unsigned char digit = (unsigned char)(frac_part / (multiplier / 10));
            LCD_SendChar(digit + '0');
            frac_part %= (multiplier / 10);
            multiplier /= 10;
        }
    }
}

// -----------------------------------------------------------------------------
// Tiện ích Vị trí
// -----------------------------------------------------------------------------
void LCD_Print(unsigned char row, unsigned char col, const char *str)
{
    LCD_SetCursor(row, col);
    LCD_SendString(str);
}

void LCD_PrintNumAt(unsigned char row, unsigned char col, unsigned int num)
{
    LCD_SetCursor(row, col);
    LCD_PrintNum(num);
}

void LCD_PrintCenter(unsigned char row, const char *str)
{
    unsigned char len = 0;
    unsigned char col;
    const char *p = str;

    while (*p++) len++;
    col = (len < LCD_COLS) ? (LCD_COLS - len) / 2 : 0;

    LCD_SetCursor(row, col);
    LCD_SendString(str);
}

// -----------------------------------------------------------------------------
// Điều khiển Trạng thái (Quản lý State Mask tập trung)
// -----------------------------------------------------------------------------
void LCD_Backlight(unsigned char state)
{
    _lcd_backlight_mask = state ? BIT_BACKLIGHT : 0x00;
    LCD_I2C_WriteByte(_lcd_backlight_mask);
}

void LCD_Display(unsigned char state)
{
    if (state) _lcd_control_mask |= 0x04;
    else       _lcd_control_mask &= ~0x04;
    LCD_ApplyControl();
}

void LCD_Cursor(unsigned char state)
{
    if (state) _lcd_control_mask |= 0x02;
    else       _lcd_control_mask &= ~0x02;
    LCD_ApplyControl();
}

void LCD_Blink(unsigned char state)
{
    if (state) _lcd_control_mask |= 0x01;
    else       _lcd_control_mask &= ~0x01;
    LCD_ApplyControl();
}

// -----------------------------------------------------------------------------
// CGRAM (Ký tự Tùy chỉnh)
// -----------------------------------------------------------------------------
void LCD_CreateChar(unsigned char slot, unsigned char *pattern)
{
    unsigned char i;
    slot &= 0x07;
    LCD_SendCmd(0x40 | (slot << 3));
    for (i = 0; i < 8; i++) LCD_SendData(pattern[i]);
    LCD_SendCmd(0x80);
}