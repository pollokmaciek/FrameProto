/**
 * @file app_config.hpp
 */
#pragma once

#if defined(ESP_PLATFORM)

#include <esp_log.h>

#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <freertos/task.h>

#define APP_LOG_TAG "app"
#define APP_DEBUG 1
#if APP_DEBUG
#define APP_LOGI(...) ESP_LOGI(APP_LOG_TAG, __VA_ARGS__)
#define APP_LOGW(...) ESP_LOGW(APP_LOG_TAG, __VA_ARGS__)
#define APP_LOGE(...) ESP_LOGE(APP_LOG_TAG, __VA_ARGS__)
#else
#define APP_LOGI(...)                                                          \
  do {                                                                         \
  } while (0)
#define APP_LOGW(...)                                                          \
  do {                                                                         \
  } while (0)
#define APP_LOGE(...)                                                          \
  do {                                                                         \
  } while (0)
#endif /* APP_DEBUG */

#endif /* ESP_PLATFORM */
