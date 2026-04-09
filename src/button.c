#include "button.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "driver/gpio.h"
#include "esp_rom_sys.h"

static QueueHandle_t s_btn_queue = NULL;

// ISR: runs in IRAM, to keep minimal just notifies the task
static void IRAM_ATTR gpio_isr_handler(void *arg) {
    btn_event_t evt = BTN_EVENT_PRESS;
    // Use FromISR variant so it's ISR safe
    BaseType_t higher_priority_woken = pdFALSE;
    xQueueSendFromISR(s_btn_queue, &evt, &higher_priority_woken);
    // Yield to higher priority task if one was unblocked
    portYIELD_FROM_ISR(higher_priority_woken);
}

static void button_task(void *pvParameters) {
    btn_event_t evt;
    TickType_t last_press_time = 0;

    while (1) {
        // Block indefinitely until ISR sends an event
        if (xQueueReceive(s_btn_queue, &evt, portMAX_DELAY)) {

            // Debounce
            TickType_t now = xTaskGetTickCount();
            if ((now - last_press_time) < pdMS_TO_TICKS(DEBOUNCE_MS)) {
                continue;  // Too soon, discard
            }
            last_press_time = now;

            // Forward the validated press to whoever owns the queue
            // (the lcd_task queue, passed in at init)
            QueueHandle_t *out_queue = (QueueHandle_t *)pvParameters;
            xQueueSend(*out_queue, &evt, 0);  // Non-blocking send to LCD task
        }
    }
}

void button_init(QueueHandle_t lcd_queue) {
    // Internal ISR queue (deep enough to absorb bounce noise)
    s_btn_queue = xQueueCreate(10, sizeof(btn_event_t));

    gpio_config_t cfg = {
        .pin_bit_mask = (1ULL << BUTTON_GPIO),
        .mode         = GPIO_MODE_INPUT,
        .pull_up_en   = GPIO_PULLUP_ENABLE,    // Button wired to GND
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type    = GPIO_INTR_NEGEDGE,     // Trigger on falling edge (press)
    };
    gpio_config(&cfg);

    // Install global ISR service (once per project)
    gpio_install_isr_service(0);
    gpio_isr_handler_add(BUTTON_GPIO, gpio_isr_handler, NULL);

    xTaskCreate(
        button_task,
        "button_task",
        2048,
        (void *)&lcd_queue,   // Pass lcd_queue through so button_task can forward to it
        10,                   // Higher priority than lcd_task so debounce is responsive
        NULL
    );
}