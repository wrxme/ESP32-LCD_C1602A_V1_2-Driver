#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "lcd_c1602A_v1_2.h"
#include "button.h"
#include <string.h>
#include <stdio.h>

// Messages to cycle through
static const char *MESSAGES[][2] = {
    { "Hello World!",    "Press btn->next"},
    { "Words of",        "encouragement"  },
    { "LCD-1602AV1.2",   "ST7066U-0A."    },
    { "WEEEEEEEEEEEEEE", "WOOOOOOOOOOOOOO"},
};
#define MESSAGE_COUNT (sizeof(MESSAGES) / sizeof(MESSAGES[0]))

static void lcd_task(void *pvParameters) {
    QueueHandle_t *btn_queue = (QueueHandle_t *)pvParameters;

    lcd_init();

    uint8_t msg_index = 0;
    btn_event_t evt;

    // Show first message immediately
    lcd_set_cursor(0, 0);
    lcd_write_string(MESSAGES[msg_index][0]);
    lcd_set_cursor(0, 1);
    lcd_write_string(MESSAGES[msg_index][1]);

    while (1) {
        // Block until button sends an event
        if (xQueueReceive(*btn_queue, &evt, portMAX_DELAY)) {
            msg_index = (msg_index + 1) % MESSAGE_COUNT;

            lcd_clear();

            lcd_set_cursor(0, 0);
            lcd_write_string(MESSAGES[msg_index][0]);
            lcd_set_cursor(0, 1);
            lcd_write_string(MESSAGES[msg_index][1]);
        }
    }
}

void app_main(void) {
    // Queue between button_task and lcd_task
    QueueHandle_t btn_to_lcd = xQueueCreate(5, sizeof(btn_event_t));

    // button_init sets up GPIO, ISR, and its own internal task
    button_init(btn_to_lcd);

    xTaskCreate(
        lcd_task,
        "lcd_task",
        2048,
        (void *)&btn_to_lcd,
        5,
        NULL
    );
}