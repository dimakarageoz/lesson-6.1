#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/timers.h"
#include "esp_system.h"
#include "esp_log.h"
#include "driver/gpio.h"
#include "timer_config.h"

#define GPIO_OUTPUT_PIN_SEL ((1ULL << GPIO_NUM_9) | (1ULL << GPIO_NUM_10) | (1ULL << GPIO_NUM_11))

static const char *TAG = "MAIN";

static TaskHandle_t pin_task_handles[3] = {NULL};

static TimerHandle_t pin_timers[3] = {NULL};

static const uint32_t gpio_pins[3] = {GPIO_NUM_9, GPIO_NUM_10, GPIO_NUM_11};

static void timer_callback(TimerHandle_t xTimer)
{
    TaskHandle_t *pxTaskHandle = (TaskHandle_t *)pvTimerGetTimerID(xTimer);
    if (pxTaskHandle != NULL && *pxTaskHandle != NULL) {
        xTaskNotifyGive(*pxTaskHandle);
    }
}

static void gpio_control_task(void *pvParameters)
{
    uint32_t gpio_num = (uint32_t)pvParameters;
    ESP_LOGI(TAG, "GPIO %lu control task started", gpio_num);
    uint8_t pin_state = 0;
    
    while (1) {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
        pin_state = !pin_state;
        gpio_set_level(gpio_num, pin_state);
        ESP_LOGI(TAG, "Pin %lu set to: %d", gpio_num, pin_state);
    }
}

static void configure_gpio_outputs(void)
{
    gpio_config_t io_conf = {
        .pin_bit_mask = GPIO_OUTPUT_PIN_SEL,
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };
    gpio_config(&io_conf);
    ESP_LOGI(TAG, "GPIO pins %d, %d, %d configured as digital outputs", GPIO_NUM_9, GPIO_NUM_10, GPIO_NUM_11);
}

void app_main(void)
{
    ESP_LOGI(TAG, "Starting application...");
    
    configure_gpio_outputs();
    
    const uint32_t timer_periods[3] = TIMER_PERIODS_MS;
    const char *task_names[3] = {"Led1_Task", "Led2_Task", "Led3_Task"};
    const char *timer_names[3] = {"Timer_Led1", "Timer_Led2", "Timer_Led3"};
    
    for (int i = 0; i < 3; i++) {
        xTaskCreate(gpio_control_task, task_names[i], 2048, (void *)gpio_pins[i], 2, &pin_task_handles[i]);
        
        pin_timers[i] = xTimerCreate(
            timer_names[i],
            pdMS_TO_TICKS(timer_periods[i]),
            pdTRUE,
            &pin_task_handles[i],
            timer_callback
        );
    }
    
    ESP_LOGI(TAG, "Tasks and timers created");
    
    for (int i = 0; i < 3; i++) {
        if (pin_timers[i] != NULL) {
            xTimerStart(pin_timers[i], 0);
        } else {
            ESP_LOGE(TAG, "Failed to create timer %d", i);
        }
    }
    
    ESP_LOGI(TAG, "All timers started");
}
