#include <stdio.h>
#include <string.h>

#include "esp_log.h"
#include "esp_system.h"

#include "inc/SubrotinasProtocoloTCP.h"
#include "inc/global.h"


void processaMensagemTCPServer(char *mensagem, char *resposta)
{
    ESP_LOGI(TAG_TCP, "Mensagem recebida: %s", mensagem);
    int16_t index = indexOf(mensagem, "$,");
    uint8_t comando = 0;

    // Verifica identificador do comando
    if (index < 0) { //por enquanto somente tem o comando 01
        strcpy(resposta, "ERROR,COMANDO_INVALIDO");
        return;
    }

    comando = (uint8_t)atoi(mensagem + index + 2);

    if(comando == 1) { //Comando 1: App
        index += 5; // pula o identificador dos dados
        for(uint16_t i = 0; i < 4; i++) {
            char *separador = strchr(mensagem + index, ',');

            if(separador == NULL) {
                strcpy(resposta, "ERROR,FORMATO_INVALIDO");
                return;
            }

            *separador = '\0';
            char *valorStr = separador + 1;

            // Valida valor: deve ser um número inteiro
            int valor = atoi(mensagem + index);
            if(valor < 0 || valor > 4095) { // exemplo de validação
                strcpy(resposta, "ERROR,VALOR_INVALIDO");
                return;
            }

            valorMotor[i] = (uint16_t)valor;

            index = (uint16_t)(valorStr - mensagem);
        }

        ESP_LOGI(TAG_TCP, "Valores recebidos: %u %u %u %u", valorMotor[0], valorMotor[1], valorMotor[2], valorMotor[3]);

        for(uint8_t i = 0; i < 4; i++) {
            if(contadorTimeoutAP[i] >= TIMEOUT_AP) { //Caso reporta ao app
                valorFrequenciaMotor[i] = -1;
            }
        }

        strcpy(resposta, "$,01,");
        char dataChar[32];
        sprintf(dataChar, "%d,%d,%d,%d,\r\n", valorFrequenciaMotor[0], valorFrequenciaMotor[1], valorFrequenciaMotor[2], valorFrequenciaMotor[3]);
        strcat(resposta, dataChar);
        ESP_LOGI(TAG_TCP, "Resposta enviada: %s", resposta);
    }
    else if(comando == 2) { //Comando 2: Recebe frequencia do motor e envia valor pwm
        uint8_t motorIndex = 0;
        index += 5; // pula o identificador dos dados
        for(uint16_t i = 0; i < 2; i++) {
            char *separador = strchr(mensagem + index, ',');

            if(separador == NULL) {
                strcpy(resposta, "ERROR,FORMATO_INVALIDO");
                return;
            }

            *separador = '\0';
            char *valorStr = separador + 1;

            // Valida valor: deve ser um número inteiro
            int valor = atoi(mensagem + index);
            if(i == 0) {
                if(valor <= 0 || valor > 4) { // exemplo de validação
                    ESP_LOGE(TAG_TCP, "Index do motor inválido: %d", valor);
                    return;
                }
                motorIndex = (uint8_t)(valor - 1);
            } else {
                if(valor < 0 || valor > 9999) { // exemplo de validação
                    ESP_LOGE(TAG_TCP, "Valor do motor inválido: %d", valor);
                    return;
                }
                valorFrequenciaMotor[motorIndex] = (uint16_t)valor;
                contadorTimeoutAP[motorIndex] = 0; // Reinicia o contador de timeout para este motor
            }

            index = (uint16_t)(valorStr - mensagem);
        }

        ESP_LOGI(TAG_TCP, "Motor: %u - Frequência: %u", motorIndex + 1, valorFrequenciaMotor[motorIndex]);

        strcpy(resposta, "$,02,");
        char dataChar[16];
        sprintf(dataChar, "%u,\r\n", valorMotor[motorIndex]);
        strcat(resposta, dataChar);
        ESP_LOGI(TAG_TCP, "Resposta enviada: %s", resposta);
    }
    else {
        strcpy(resposta, "ERROR,COMANDO_INVALIDO");
    }
}


void processaMensagemTCPClient(char *mensagem)
{
    int16_t index = indexOf(mensagem, "$,");
    uint8_t comando = 0;

    // Verifica identificador do comando
    if (index < 0) { //por enquanto somente tem o comando 01
        ESP_LOGW(TAG_TCP, "ERROR,COMANDO_INVALIDO");
        return;
    }
    
    comando = (uint8_t)atoi(mensagem + index + 2);

    index += 5; // pula o identificador dos dados

    if(comando == 2) { //por enquanto apenas comando 2
        char *separador = strchr(mensagem + index, ',');

        if(separador == NULL) {
            ESP_LOGW(TAG_TCP, "ERROR,FORMATO_INVALIDO");
            return;
        }

        *separador = '\0';

        // Valida valor: deve ser um número inteiro
        int valor = atoi(mensagem + index);
        if(valor < 0 || valor > 4095) { // exemplo de validação
            ESP_LOGW(TAG_TCP, "ERROR,VALOR_INVALIDO");
            return;
        }

        valorMotorLocal = (uint16_t)valor;
        ESP_LOGI(TAG_TCP, "Valor Recebido: %u", valorMotorLocal);
    }

}