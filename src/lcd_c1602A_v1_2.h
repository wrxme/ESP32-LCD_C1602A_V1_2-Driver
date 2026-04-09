#pragma once
#include <stdint.h>
#include "driver/gpio.h"

// Pin config
#define LCD_RS   GPIO_NUM_22
#define LCD_E    GPIO_NUM_23
#define LCD_D4   GPIO_NUM_18
#define LCD_D5   GPIO_NUM_19
#define LCD_D6   GPIO_NUM_21
#define LCD_D7   GPIO_NUM_5

// LCD instruction codes, from datasheet
#define LCD_CMD_CLEAR           0x01   // 1.52ms
#define LCD_CMD_RETURN_HOME     0x02   // 1.52ms
#define LCD_CMD_ENTRY_MODE      0x06   // I/D=1 (increment), S=0
#define LCD_CMD_DISPLAY_ON      0x0C   // D=1, C=0, B=0
#define LCD_CMD_DISPLAY_OFF     0x08
#define LCD_CMD_CURSOR_ON       0x0E   // D=1, C=1, B=0
#define LCD_CMD_BLINK_ON        0x0F   // D=1, C=1, B=1
#define LCD_CMD_FUNCTION_SET    0x28   // DL=0 (4-bit), N=1 (2-line), F=0 (5x8)
#define LCD_DDRAM_LINE1         0x80   // Line 1 base address (0x00)
#define LCD_DDRAM_LINE2         0xC0   // Line 2 base address (0x40)

// Function definitions
void lcd_init(void);
void lcd_clear(void);
void lcd_home(void);
void lcd_set_cursor(uint8_t col, uint8_t row);  // row 0 or 1
void lcd_write_char(char c);
void lcd_write_string(const char *str);
void lcd_command(uint8_t cmd);