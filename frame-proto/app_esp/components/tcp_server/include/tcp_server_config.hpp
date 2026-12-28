/**
 * @file tcp_server_config.hpp
 */
#pragma once

#if defined(ESP_PLATFORM)

#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

#include <esp_log.h>

#define TCP_SERVER_LOG_TAG "TCP_SERVER"
#define TCP_SERVER_DEBUG 1
#if TCP_SERVER_DEBUG
#define TCP_SERVER_LOGI(...) ESP_LOGI(TCP_SERVER_LOG_TAG, __VA_ARGS__)
#define TCP_SERVER_LOGW(...) ESP_LOGW(TCP_SERVER_LOG_TAG, __VA_ARGS__)
#define TCP_SERVER_LOGE(...) ESP_LOGE(TCP_SERVER_LOG_TAG, __VA_ARGS__)
#else 
#define TCP_SERVER_LOGI(...)                                                         \
  do {                                                                         \
  } while (0)
#define TCP_SERVER_LOGW(...)                                                         \
  do {                                                                         \
  } while (0)
#define TCP_SERVER_LOGE(...)                                                         \
  do {                                                                         \
  } while (0)
#endif /* TCP_SERVER_DEBUG */


#endif /* ESP_PLATFORM */

