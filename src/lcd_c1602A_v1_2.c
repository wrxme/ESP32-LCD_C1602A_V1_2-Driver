#include "lcd_c1602A_v1_2.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"

// Low level helpers

static void delay_ms(uint32_t ms) {
    vTaskDelay(pdMS_TO_TICKS(ms));
}

static void delay_us(uint32_t us) {
    // esp_rom_delay_us is available in ESP-IDF for short delays
    esp_rom_delay_us(us);
}

static void gpio_setup(void) {
    gpio_config_t cfg = {
        .pin_bit_mask = (1ULL << LCD_RS)  |
                        (1ULL << LCD_E)   |
                        (1ULL << LCD_D4)  |
                        (1ULL << LCD_D5)  |
                        (1ULL << LCD_D6)  |
                        (1ULL << LCD_D7),
        .mode         = GPIO_MODE_OUTPUT,
        .pull_up_en   = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type    = GPIO_INTR_DISABLE,
    };
    gpio_config(&cfg);
}

// Pulse the Enable pin to latch data, Tpw min 140ns, Tc min 1200ns
static void pulse_enable(void) {
    gpio_set_level(LCD_E, 0);
    delay_us(1);
    gpio_set_level(LCD_E, 1);
    delay_us(1);   // Enable pulse width >= 140ns
    gpio_set_level(LCD_E, 0);
    delay_us(50);  // Command settle time >= 37us
}

// Send 4 bits on D4-D7
static void write_nibble(uint8_t nibble) {
    gpio_set_level(LCD_D4, (nibble >> 0) & 0x01);
    gpio_set_level(LCD_D5, (nibble >> 1) & 0x01);
    gpio_set_level(LCD_D6, (nibble >> 2) & 0x01);
    gpio_set_level(LCD_D7, (nibble >> 3) & 0x01);
    pulse_enable();
}

//Public functions

void lcd_command(uint8_t cmd) {
    gpio_set_level(LCD_RS, 0);          // RS=0: instruction register
    write_nibble((cmd >> 4) & 0x0F);    // High nibble first
    write_nibble(cmd & 0x0F);           // Low nibble second

    // Long commands need extra delay (Clear/Home = 1.52ms per datasheet)
    if (cmd == LCD_CMD_CLEAR || cmd == LCD_CMD_RETURN_HOME) {
        delay_ms(2);
    }
}

static void lcd_write_data(uint8_t data) {
    gpio_set_level(LCD_RS, 1);          // RS=1: data register
    write_nibble((data >> 4) & 0x0F);
    write_nibble(data & 0x0F);
}

// 4-bit initialization sequence
void lcd_init(void) {
    gpio_setup();

    // Power-on delay
    delay_ms(50);

    gpio_set_level(LCD_RS, 0);
    gpio_set_level(LCD_E,  0);

    // Garuntees sync from unknown state
    write_nibble(0x03); delay_ms(5);
    write_nibble(0x03); delay_ms(1);
    write_nibble(0x03); delay_ms(1);

    // Switch to 4-bit mode
    write_nibble(0x02); delay_ms(1);

    // Now fully in 4-bit mode — send real config commands
    lcd_command(LCD_CMD_FUNCTION_SET);  // 4-bit, 2-line, 5x8 font
    lcd_command(LCD_CMD_DISPLAY_OFF);   // Display off
    lcd_command(LCD_CMD_CLEAR);         // Clear display
    lcd_command(LCD_CMD_ENTRY_MODE);    // Entry mode: increment, no shift
    lcd_command(LCD_CMD_DISPLAY_ON);    // Display on, cursor off, blink off
}

void lcd_clear(void) {
    lcd_command(LCD_CMD_CLEAR);
}

void lcd_home(void) {
    lcd_command(LCD_CMD_RETURN_HOME);
}

// col: 0-15, row: 0 or 1
// DDRAM addresses: Line 1 = 0x00-0x27, Line 2 = 0x40-0x67
void lcd_set_cursor(uint8_t col, uint8_t row) {
    uint8_t addr = (row == 0) ? LCD_DDRAM_LINE1 : LCD_DDRAM_LINE2;
    lcd_command(addr + col);
}

void lcd_write_char(char c) {
    lcd_write_data((uint8_t)c);
}

void lcd_write_string(const char *str) {
    while (*str) {
        lcd_write_char(*str++);
    }
}