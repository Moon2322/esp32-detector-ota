/*
 * ESP32 OTA con GitHub Releases
 * URL automática que siempre apunta a la última versión
 */

#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_system.h"
#include "esp_event.h"
#include "esp_log.h"
#include "esp_ota_ops.h"
#include "esp_http_client.h"
#include "esp_https_ota.h"
#include "esp_wifi.h"
#include "esp_tls.h"
#include "nvs_flash.h"
#include "driver/gpio.h"
#include "esp_timer.h"
#include "esp_netif.h"

static const char *TAG = "ESP32_GITHUB_OTA";

// ===== CONFIGURACIÓN =====
#define PIN_LED GPIO_NUM_25
#define PIN_PIR GPIO_NUM_12

// ===== WIFI =====
#define WIFI_SSID      "Mega_2.4G_64FE"        // 🔧 Tu red WiFi
#define WIFI_PASS      "N9hzbGXt"              // 🔧 Tu contraseña

// ===== GITHUB RELEASES OTA =====
// URL mágica que SIEMPRE apunta a la última versión
#define GITHUB_OTA_URL "https://github.com/TU_USUARIO/TU_REPO/releases/latest/download/firmware.bin"

// Variables globales
static int detector_activo = 1;
static int contador_detecciones = 0;

// ===== CERTIFICADO GITHUB (RAÍZ DIGICERT) =====
// GitHub usa DigiCert, más confiable que Let's Encrypt
const char github_root_ca[] = 
"-----BEGIN CERTIFICATE-----\n"
"MIIDrzCCApegAwIBAgIQCDvgVpBCRrGhdWrJWZHHSjANBgkqhkiG9w0BAQUFADBh\n"
"MQswCQYDVQQGEwJVUzEVMBMGA1UEChMMRGlnaUNlcnQgSW5jMRkwFwYDVQQLExB3\n"
"d3cuZGlnaWNlcnQuY29tMSAwHgYDVQQDExdEaWdpQ2VydCBHbG9iYWwgUm9vdCBD\n"
"QTAeFw0wNjExMTAwMDAwMDBaFw0zMTExMTAwMDAwMDBaMGExCzAJBgNVBAYTAlVT\n"
"MRUwEwYDVQQKEwxEaWdpQ2VydCBJbmMxGTAXBgNVBAsTEHd3dy5kaWdpY2VydC5j\n"
"b20xIDAeBgNVBAMTF0RpZ2lDZXJ0IEdsb2JhbCBSb290IENBMIIBIjANBgkqhkiG\n"
"9w0BAQEFAAOCAQ8AMIIBCgKCAQEA4jvhEXLeqKTTo1eqUKKPC3eQyaKl7hLOllsB\n"
"CSDMAZOnTjC3U/dDxGkAV53ijSLdhwZAAIEJzs4bg7/fzTtxRuLWZscFs3YnFo97\n"
"nh6Vfe63SKMI2tavegw5BmV/Sl0fvBf4q77uKNd0f3p4mVmFaG5cIzJLv07A6Fpt\n"
"43C/dxC//AH2hdmoRBBYMql1GNXRor5H4idq9Joz+EkIYIvUX7Q6hL+hqkpMfT7P\n"
"T19sdl6gSzeRntwi5m3OFBqOasv+zbMUZBfHWymeMr/y7vrTC0LUq7dBMtoM1O/4\n"
"gdW7jVg/tRvoSSiicNoxBN33shbyTApOB6jtSj1etX+jkMOvJwIDAQABo2MwYTAO\n"
"BgNVHQ8BAf8EBAMCAYYwDwYDVR0TAQH/BAUwAwEB/zAdBgNVHQ4EFgQUA95QNVbR\n"
"TLtm8KPiGxvDl7I90VUwHwYDVR0jBBgwFoAUA95QNVbRTLtm8KPiGxvDl7I90VUw\n"
"DQYJKoZIhvcNAQEFBQADggEBAMucN6pIExIK+t1EnE9SsPTfrgT1eXkIoyQY/Esr\n"
"hMAtudXH/vTBH1jLuG2cenTnmCmrEbXjcKChzUyImZOMkXDiqw8cvpOp/2PV5Adg\n"
"06O/nVsJ8dWO41P0jmP6P6fbtGbfYmbW0W5BjfIttep3Sp+dWOIrWcBAI+0tKIJF\n"
"PnlUkiaY4IBIqDfv8NZ5YBberOgOzW6sRBc4L0na4UU+Krk2U886UAb3LujEV0ls\n"
"YSEY1QSteDwsOoBrp+uvFRTp2InBuThs4pFsiv9kuXclVzDAGySj4dzp30d8tbQk\n"
"CAUw7C29C79Fv1C5qfPrmAESrciIxpg0X40KPMbp1ZWVbd4=\n"
"-----END CERTIFICATE-----\n";

// ===== WIFI SIMPLE =====
void wifi_init_simple(void)
{
    esp_netif_create_default_wifi_sta();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));

    wifi_config_t wifi_config = {
        .sta = {
            .ssid = WIFI_SSID,
            .password = WIFI_PASS,
        },
    };
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_config));
    ESP_ERROR_CHECK(esp_wifi_start());
    ESP_ERROR_CHECK(esp_wifi_connect());

    ESP_LOGI(TAG, "✅ WiFi configurado, conectando...");
}

// ===== OTA CON GITHUB RELEASES =====
esp_err_t github_ota_event_handler(esp_http_client_event_t *evt)
{
    switch (evt->event_id) {
    case HTTP_EVENT_ERROR:
        ESP_LOGD(TAG, "HTTP_EVENT_ERROR");
        break;
    case HTTP_EVENT_ON_CONNECTED:
        ESP_LOGD(TAG, "HTTP_EVENT_ON_CONNECTED");
        break;
    case HTTP_EVENT_HEADER_SENT:
        ESP_LOGD(TAG, "HTTP_EVENT_HEADER_SENT");
        break;
    case HTTP_EVENT_ON_HEADER:
        ESP_LOGD(TAG, "HTTP_EVENT_ON_HEADER, key=%s, value=%s", evt->header_key, evt->header_value);
        break;
    case HTTP_EVENT_ON_DATA:
        ESP_LOGD(TAG, "HTTP_EVENT_ON_DATA, len=%d", evt->data_len);
        if (!esp_http_client_is_chunked_response(evt->client)) {
            // Mostrar progreso de descarga
            int total_len = esp_http_client_get_content_length(evt->client);
            if (total_len > 0) {
                int current_len = evt->data_len;
                static int downloaded = 0;
                downloaded += current_len;
                int percentage = (downloaded * 100) / total_len;
                ESP_LOGI(TAG, "📥 Descargando firmware: %d%% (%d/%d bytes)", 
                         percentage, downloaded, total_len);
            }
        }
        break;
    case HTTP_EVENT_ON_FINISH:
        ESP_LOGD(TAG, "HTTP_EVENT_ON_FINISH");
        break;
    case HTTP_EVENT_DISCONNECTED:
        ESP_LOGD(TAG, "HTTP_EVENT_DISCONNECTED");
        break;
    case HTTP_EVENT_REDIRECT:
        ESP_LOGD(TAG, "HTTP_EVENT_REDIRECT");
        break;
    }
    return ESP_OK;
}

void github_ota_task(void *pvParameter)
{
    ESP_LOGI(TAG, "🚀 Iniciando OTA desde GitHub Releases");
    ESP_LOGI(TAG, "📦 URL: %s", GITHUB_OTA_URL);
    
    // Configuración HTTP con certificado GitHub
    esp_http_client_config_t config = {
        .url = GITHUB_OTA_URL,
        .event_handler = github_ota_event_handler,
        .keep_alive_enable = true,
        .timeout_ms = 30000,
        .buffer_size = 1024,
        .buffer_size_tx = 1024,
        .cert_pem = github_root_ca,  // Certificado DigiCert para GitHub
        .skip_cert_common_name_check = false,  // Verificar certificado
    };

    esp_https_ota_config_t ota_config = {
        .http_config = &config,
        .bulk_flash_erase = false,
        .partial_http_download = true,
    };
    
    ESP_LOGI(TAG, "🔐 Conectando con certificado GitHub DigiCert...");
    esp_err_t ret = esp_https_ota(&ota_config);
    
    if (ret == ESP_OK) {
        ESP_LOGI(TAG, "🎉 ¡OTA exitoso desde GitHub Releases! Reiniciando...");
        esp_restart();
    } else {
        ESP_LOGE(TAG, "❌ OTA falló: %s", esp_err_to_name(ret));
        ESP_LOGI(TAG, "🔍 Verifica:");
        ESP_LOGI(TAG, "   - URL del repositorio correcta");
        ESP_LOGI(TAG, "   - Release existe con archivo firmware.bin");
        ESP_LOGI(TAG, "   - Repositorio es público");
        ESP_LOGI(TAG, "   - Conexión a internet estable");
        
        // Intentar sin verificar certificado (backup)
        ESP_LOGI(TAG, "🔄 Intentando sin verificar certificado...");
        
        esp_http_client_config_t fallback_config = {
            .url = GITHUB_OTA_URL,
            .event_handler = github_ota_event_handler,
            .keep_alive_enable = true,
            .timeout_ms = 30000,
            .buffer_size = 1024,
            .buffer_size_tx = 1024,
            .skip_cert_common_name_check = true,
            .use_global_ca_store = false,
        };
        
        esp_https_ota_config_t fallback_ota_config = {
            .http_config = &fallback_config,
            .bulk_flash_erase = false,
            .partial_http_download = true,
        };
        
        ret = esp_https_ota(&fallback_ota_config);
        
        if (ret == ESP_OK) {
            ESP_LOGI(TAG, "🎉 ¡OTA exitoso (modo fallback)! Reiniciando...");
            esp_restart();
        } else {
            ESP_LOGE(TAG, "❌ OTA completamente falló: %s", esp_err_to_name(ret));
        }
    }
    
    vTaskDelete(NULL);
}

// ===== DETECTOR DE MOVIMIENTO =====
void detector_task(void *pvParameter)
{
    ESP_LOGI(TAG, "🚀 Detector de movimiento iniciado");
    
    // Configurar hardware
    gpio_config_t led_config = {
        .pin_bit_mask = (1ULL << PIN_LED),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };
    gpio_config(&led_config);
    
    gpio_config_t pir_config = {
        .pin_bit_mask = (1ULL << PIN_PIR),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };
    gpio_config(&pir_config);
    
    gpio_set_level(PIN_LED, 0);
    
    // Variables del detector
    bool movimiento_detectado = false;
    int64_t tiempo_deteccion = 0;
    const int LED_ON_TIME_MS = 3000;
    
    while (1) {
        if (!detector_activo) {
            vTaskDelay(pdMS_TO_TICKS(1000));
            continue;
        }
        
        int estado_pir = gpio_get_level(PIN_PIR);
        
        if (estado_pir == 1 && !movimiento_detectado) {
            movimiento_detectado = true;
            tiempo_deteccion = esp_timer_get_time() / 1000;
            contador_detecciones++;
            
            gpio_set_level(PIN_LED, 1);
            ESP_LOGI(TAG, "🚶 ¡MOVIMIENTO #%d DETECTADO!", contador_detecciones);
        }
        
        if (estado_pir == 0 && movimiento_detectado) {
            ESP_LOGI(TAG, "✅ Fin de movimiento");
        }
        
        if (movimiento_detectado) {
            int64_t tiempo_actual = esp_timer_get_time() / 1000;
            if (tiempo_actual - tiempo_deteccion > LED_ON_TIME_MS) {
                gpio_set_level(PIN_LED, 0);
                movimiento_detectado = false;
                ESP_LOGI(TAG, "💡 LED apagado - Listo para nuevo movimiento");
            }
        }
        
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}

// ===== TAREA DE CONTROL =====
void control_task(void *pvParameter)
{
    int contador_horas = 0;
    
    while (1) {
        vTaskDelay(pdMS_TO_TICKS(3600000)); // Cada hora (60*60*1000)
        contador_horas++;
        
        ESP_LOGI(TAG, "📊 Estadísticas - Hora %d:", contador_horas);
        ESP_LOGI(TAG, "   Detecciones: %d", contador_detecciones);
        ESP_LOGI(TAG, "   Detector: %s", detector_activo ? "Activo" : "Inactivo");
        ESP_LOGI(TAG, "   Memoria libre: %d bytes", esp_get_free_heap_size());
        
        // Verificación automática cada 6 horas
        if (contador_horas % 6 == 0) {
            ESP_LOGI(TAG, "⏰ Verificación automática de actualización...");
            xTaskCreate(&github_ota_task, "auto_github_ota", 8192, NULL, 5, NULL);
        }
    }
}

void app_main(void)
{
    ESP_LOGI(TAG, "🚀 === DETECTOR IoT + GITHUB RELEASES OTA ===");
    ESP_LOGI(TAG, "📦 GitHub: %s", GITHUB_OTA_URL);
    ESP_LOGI(TAG, "🔐 Certificado: DigiCert (GitHub)");
    ESP_LOGI(TAG, "=======================================");
    
    // Inicializar NVS
    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        err = nvs_flash_init();
    }
    ESP_ERROR_CHECK(err);
    
    // Inicializar red
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    
    // Test LED inicial
    gpio_set_direction(PIN_LED, GPIO_MODE_OUTPUT);
    for (int i = 0; i < 3; i++) {
        gpio_set_level(PIN_LED, 1);
        vTaskDelay(pdMS_TO_TICKS(200));
        gpio_set_level(PIN_LED, 0);
        vTaskDelay(pdMS_TO_TICKS(200));
    }
    
    // Conectar WiFi
    wifi_init_simple();
    
    // Esperar conexión WiFi
    ESP_LOGI(TAG, "⏳ Esperando conexión WiFi estable...");
    vTaskDelay(pdMS_TO_TICKS(10000));
    
    // Crear tareas
    xTaskCreate(&detector_task, "detector", 4096, NULL, 10, NULL);
    xTaskCreate(&control_task, "control", 4096, NULL, 5, NULL);
    
    // OTA inicial después de 30 segundos
    ESP_LOGI(TAG, "⏰ OTA programado en 30 segundos...");
    vTaskDelay(pdMS_TO_TICKS(30000));
    ESP_LOGI(TAG, "🔄 Verificando actualización inicial desde GitHub...");
    xTaskCreate(&github_ota_task, "initial_github_ota", 8192, NULL, 5, NULL);
    
    ESP_LOGI(TAG, "");
    ESP_LOGI(TAG, "🎉 ¡SISTEMA INICIADO!");
    ESP_LOGI(TAG, "🚶 Detector funcionando");
    ESP_LOGI(TAG, "📦 OTA automático cada 6 horas desde GitHub");
    ESP_LOGI(TAG, "=======================================");
}