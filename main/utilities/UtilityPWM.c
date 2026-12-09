#include <stdio.h>
#include "inc/global.h"
#include "inc/UtilityPWM.h"
#include "driver/ledc.h"
#include "esp_log.h"

#include "nvs.h"
#include "nvs_flash.h"

void salvaNumeroMotor() {
    nvs_handle_t nvsHandle;
    esp_err_t err = nvs_open("storage", NVS_READWRITE, &nvsHandle);
    if (err != ESP_OK) {
        ESP_LOGE(TAG_MOTOR, "Erro ao abrir NVS: %s", esp_err_to_name(err));
        return;
    }

    err = nvs_set_u8(nvsHandle, "numero_motor", numeroMotor);
    if (err != ESP_OK) {
        ESP_LOGE(TAG_MOTOR, "Erro ao salvar numero do motor: %s", esp_err_to_name(err));
    } else {
        ESP_LOGI(TAG_MOTOR, "Numero do motor salvo com sucesso: %d", numeroMotor);
    }

    err = nvs_commit(nvsHandle);
    if (err != ESP_OK) {
        ESP_LOGE(TAG_MOTOR, "Erro ao confirmar alterações na NVS: %s", esp_err_to_name(err));
    }

    nvs_close(nvsHandle);
}

void carregaNumeroMotor() {
    nvs_handle_t nvsHandle;
    esp_err_t err = nvs_open("storage", NVS_READONLY, &nvsHandle);
    if (err != ESP_OK) {
        ESP_LOGE(TAG_MOTOR, "Erro ao abrir NVS: %s", esp_err_to_name(err));
        return;
    }

    uint8_t valorLido = 0;
    err = nvs_get_u8(nvsHandle, "numero_motor", &valorLido);
    if (err == ESP_OK) {
        numeroMotor = valorLido;
        ESP_LOGI(TAG_MOTOR, "Numero do motor carregado com sucesso: %d", numeroMotor);
    } else if (err == ESP_ERR_NVS_NOT_FOUND) {
        ESP_LOGW(TAG_MOTOR, "Numero do motor não encontrado na NVS. Usando valor padrão.");
        numeroMotor = MOTOR_NAO_CONFIGURADO; // Valor padrão
    } else {
        ESP_LOGE(TAG_MOTOR, "Erro ao ler numero do motor da NVS: %s", esp_err_to_name(err));
        numeroMotor = MOTOR_NAO_CONFIGURADO; // Valor padrão
    }

    nvs_close(nvsHandle);
}

void pwmInit() {
    ledc_timer_config_t ledc_timer = {
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .timer_num = LEDC_TIMER_0,
        .duty_resolution = LEDC_TIMER_12_BIT,
        .freq_hz = 5000,
        .clk_cfg = LEDC_AUTO_CLK
    };

    ledc_timer_config(&ledc_timer);

    ledc_channel_config_t ledc_channel = {
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .channel = LEDC_CHANNEL_0,
        .timer_sel = LEDC_TIMER_0,
        .intr_type = LEDC_INTR_DISABLE,
        .gpio_num = MOTOR_PWM,
        .duty = 0,
        .hpoint = 0
    };

    ledc_channel_config(&ledc_channel);
}

void updatePWM(uint16_t valor) {
    ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, valor); //ATÉ 4095 (12 bits)
    ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0);
}

void atualizaMotor() {
    static uint16_t valorRampaPWM = 0;
    uint16_t diferencaPWM = 0;

    if(!flagAtualizaMotor) {
        return;
    }

    if(contadorTimeoutSTA >= TIMEOUT_AP) { //Caso timeout desliga o motor
        valorMotorLocal = 0;
    }

    if(valorMotorLocal > valorRampaPWM) {
        diferencaPWM = valorMotorLocal - valorRampaPWM;

        if(diferencaPWM > PASSO_RAMPA) {
            valorRampaPWM += PASSO_RAMPA;
        }
        else {
            valorRampaPWM = valorMotorLocal;
        }
    }
    else if(valorMotorLocal < valorRampaPWM) {
        diferencaPWM = valorRampaPWM - valorMotorLocal;

        if(diferencaPWM > PASSO_RAMPA) {
            valorRampaPWM -= PASSO_RAMPA;
        }
        else {
            valorRampaPWM = valorMotorLocal;
        }
    }

    updatePWM(valorRampaPWM);

    flagAtualizaMotor = false;
}