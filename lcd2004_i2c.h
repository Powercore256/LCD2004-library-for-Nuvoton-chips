#ifndef __LCD2004_I2C_H__
#define __LCD2004_I2C_H__


// -----------------------------------------------------------------------------
// Cấu hình Phần cứng & Tần số Clock
// -----------------------------------------------------------------------------
#define LCD_I2C_ADDR        0x4E        // Địa chỉ PCF8574 (0x7E cho PCF8574A)
#define LCD_COLS            20          // Số cột
#define LCD_ROWS            4           // Số dòng
#define LCD_NUM_BUF_SIZE    6           // Buffer cho số 16-bit (0..65535 + '\0')

// Cho phép override FOSC từ Project Options hoặc main.c
#ifndef LCD_FOSC
#define LCD_FOSC            24000000UL
#endif

// Enum định dạng dòng giúp đọc code trực quan
typedef enum {
    LCD_LINE1 = 0,
    LCD_LINE2,
    LCD_LINE3,
    LCD_LINE4
} LCD_Line_t;

// -----------------------------------------------------------------------------
// API Public
// -----------------------------------------------------------------------------

// --- Khởi tạo ---
unsigned char LCD_Init(void);

// --- Thao tác cơ bản & Con trỏ ---
unsigned char LCD_Clear(void);
void          LCD_SetCursor(unsigned char row, unsigned char col);
void          LCD_SendChar(char c);
void          LCD_SendString(const char *str);

// --- In ấn Định dạng ---
void          LCD_PrintNum(unsigned int num);
void          LCD_PrintSigned(int num);
void          LCD_PrintHex(unsigned int num);
void          LCD_PrintFloat(float num, unsigned char decimals);

// --- Tiện ích Vị trí ---
void          LCD_Print(unsigned char row, unsigned char col, const char *str);
void          LCD_PrintNumAt(unsigned char row, unsigned char col, unsigned int num);
void          LCD_PrintCenter(unsigned char row, const char *str);

// --- Điều khiển Màn hình / Backlight / Cursor ---
void          LCD_Backlight(unsigned char state);   // 1 = ON, 0 = OFF
void          LCD_Display(unsigned char state);     // 1 = ON, 0 = OFF
void          LCD_Cursor(unsigned char state);      // 1 = ON, 0 = OFF
void          LCD_Blink(unsigned char state);       // 1 = ON, 0 = OFF

// --- Ký tự Tùy chỉnh (CGRAM) ---
void          LCD_CreateChar(unsigned char slot, unsigned char *pattern);

#endif /* __LCD2004_I2C_H__ */