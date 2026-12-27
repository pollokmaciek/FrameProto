/**
 * @file wifi_config.hpp
 */
#pragma once

#if defined(ESP_PLATFORM)
#include <freertos/FreeRTOS.h>

#include <esp_log.h>
#include <esp_netif.h>
#include <esp_wifi.h>
#include <esp_event.h>

#define WIFI_LOG_TAG "wifi"
#define WIFI_DEBUG 1
#if WIFI_DEBUG
#define WIFI_LOGI(...) ESP_LOGI(WIFI_LOG_TAG, __VA_ARGS__)
#define WIFI_LOGW(...) ESP_LOGW(WIFI_LOG_TAG, __VA_ARGS__)
#define WIFI_LOGE(...) ESP_LOGE(WIFI_LOG_TAG, __VA_ARGS__)
#else 
#define WIFI_LOGI(...)                                                         \
  do {                                                                         \
  } while (0)
#define WIFI_LOGW(...)                                                         \
  do {                                                                         \
  } while (0)
#define WIFI_LOGE(...)                                                         \
  do {                                                                         \
  } while (0)
#endif /* WIFI_DEBUG */

#endif /* ESP_PLATFORM */