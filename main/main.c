#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/timers.h"
#include "esp_system.h"
#include "esp_log.h"
#include "driver/gpio.h"
#include "nvs_flash.h"
#include "esp_err.h"
#include "esp_log.h"
#include <string.h>
#include <unistd.h>

#include "inc/global.h"
#include "Scheduler.c"
#include "Utils.c"
#include "utilities/UtilityGPIO.c"
#include "utilities/UtilityPWM.c"
#include "utilities/UtilityBlee.c"
#include "utilities/UtilityWifi.c"
#include "utilities/UtilityUSB.c"
#include "utilities/UtilityTCPServer.c"
#include "utilities/UtilityTCPClient.c"
#include "subrotinas/SubrotinasProtocoloTCP.c"

#include "subrotinas/SubrotinasBlee.c"


bool 
    flagLedCOM = false,

    flagAtualizaMotor = false;

uint8_t 
    modoOperacaoWifi = WIFI_MODE_STATION_USER,
    numeroMotor = MOTOR_NAO_CONFIGURADO;

uint16_t
    frequenciaMotorLocal = 0,
    valorMotorLocal = 0,

    contadorTimeoutSTA = TIMEOUT_STA;

char 
    bufferBleeRX[BUFFER_RX_SIZE],
    bufferBleeTX[BUFFER_TX_SIZE],

    wifiSSID[WIFI_SSID_SIZE],
    wifiPass[WIFI_PASS_SIZE],

    bleDeviceName[BLE_DEVICE_NAME_SIZE] = "MOTOR_001";

uint32_t bleDevicePassword = 123456;

int16_t
    valorFrequenciaMotor[4] = {-1, -1, -1, -1};

uint16_t
    valorMotor[4] = {0},
    contadorTimeoutAP[4] = {TIMEOUT_AP, TIMEOUT_AP, TIMEOUT_AP, TIMEOUT_AP};


void taskPrincipal(void * param) {
    while(1) {
        atualizaMotor();
        vTaskDelay(10 / portTICK_PERIOD_MS);
    }
}

void taskRecepcaoUSB(void *pvParameters)
{
    char buffer[USB_RX_BUFFER_SIZE];
    uint16_t posicao = 0;
    uint8_t caractere;

    ESP_LOGI(TAG_USB, "Task de recepcao USB iniciada");

    while (1)
    {
        int recebido = read(STDIN_FILENO, &caractere, 1);

        // Nenhum dado disponível
        if (recebido <= 0)
        {
            vTaskDelay(pdMS_TO_TICKS(10));
            continue;
        }

        // Ignora CR
        if (caractere == '\r')
            continue;

        // Final da mensagem
        if (caractere == '\n')
        {
            if (posicao > 0)
            {
                buffer[posicao] = '\0';

                processaMensagemUSB(buffer);

                posicao = 0;
            }

            continue;
        }

        // Armazena o caractere
        if (posicao < (USB_RX_BUFFER_SIZE - 1))
        {
            buffer[posicao++] = (char)caractere;
        }
        else
        {
            ESP_LOGW(TAG_USB, "Buffer de recepcao cheio!");

            posicao = 0;

            usbEnviaMensagem("ERROR, BUFFER_OVERFLOW");
        }
    }
}

void timer10ms(TimerHandle_t xTimer) {
    tarefas10ms();
}

void timer100ms(TimerHandle_t xTimer) {
    tarefas100ms();
}

void timer1s(TimerHandle_t xTimer) {
    tarefas1s();
}

void iniciaNVSFlash() {
    esp_err_t ret = nvs_flash_init();

    if(ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {       
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }

    ESP_ERROR_CHECK(ret);
}

void app_main(void) {
    printf("Sistema iniciado\r\n");
    esp_rom_gpio_pad_select_gpio(MOTOR_PWM);
    gpio_set_direction(MOTOR_PWM, GPIO_MODE_OUTPUT);
    esp_rom_gpio_pad_select_gpio(LED_CPU);
    gpio_set_direction(LED_CPU, GPIO_MODE_OUTPUT);
    esp_rom_gpio_pad_select_gpio(LED_COM);
    gpio_set_direction(LED_COM, GPIO_MODE_OUTPUT);
    esp_rom_gpio_pad_select_gpio(LED_IN);
    gpio_set_direction(LED_IN, GPIO_MODE_OUTPUT);
    esp_rom_gpio_pad_select_gpio(IN1);
    gpio_set_direction(IN1, GPIO_MODE_INPUT);
    gpio_set_pull_mode(IN1, GPIO_PULLUP_ONLY);
    iniciaNVSFlash();
    pwmInit();
    carregaNumeroMotor();
    configuraBlee();
    ESP_ERROR_CHECK(inicializaWifi());

    esp_err_t ret = iniciaWifiSalvo();

    if(ret != ESP_OK)
    {
        ESP_LOGE("MAIN", "Erro ao iniciar Wi-Fi: %s",
                esp_err_to_name(ret));
    }

    xTaskCreatePinnedToCore(&taskPrincipal, "Principal", 2048, NULL, 2, NULL, 0);
    xTaskCreate(&taskRecepcaoUSB, "usb_rx_task", 4096, NULL, 5, NULL);
    usbEnviaMensagem("USB_READY");

    TimerHandle_t xTimer10ms = xTimerCreate("timer10ms", pdMS_TO_TICKS(10), true, NULL, timer10ms);
    xTimerStart(xTimer10ms, 0);
    TimerHandle_t xTimer100ms = xTimerCreate("timer100ms", pdMS_TO_TICKS(100), true, NULL, timer100ms);
    xTimerStart(xTimer100ms, 0);
    TimerHandle_t xTimer1s = xTimerCreate("timer1s", pdMS_TO_TICKS(1000), true, NULL, timer1s);
    xTimerStart(xTimer1s, 0);
}