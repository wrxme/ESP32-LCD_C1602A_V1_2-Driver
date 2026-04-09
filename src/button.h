#pragma once
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "driver/gpio.h"

#define BUTTON_GPIO      GPIO_NUM_0   
#define DEBOUNCE_MS      50

typedef enum {
    BTN_EVENT_PRESS,                  // TODO: Add press combos(long, double) for message navigation
} btn_event_t;

void button_init(QueueHandle_t queue);