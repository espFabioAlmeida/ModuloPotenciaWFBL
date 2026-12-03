#include <stdio.h>
#include "inc/global.h"
#include "inc/Utils.h"
#include "inc/UtilityBlee.h"

void respondeBluetoothBlee(uint8_t comando) {
    char resposta[BUFFER_TX_SIZE];

    switch(comando) {
        case 1:
            // Comando 1: Configurar modo de operação WiFi
            snprintf(resposta, BUFFER_TX_SIZE, "$,%02d,%d,", comando, modoOperacaoWifi);
            break;

        case 2:
            // Comando 2: Configurar ssid e senha do WiFi
            ESP_LOGI(TAG, "SSID: %s", wifiSSID);
            ESP_LOGI(TAG, "PASSWORD: %s", wifiPass);
            snprintf(resposta, BUFFER_TX_SIZE, "$,%02d,%s,%s,", comando, wifiSSID, wifiPass);
            break;

        case 3:
            // Comando 3: Configurar número do motor
            snprintf(resposta, BUFFER_TX_SIZE, "$,%02d,%d,", comando, numeroMotor);
            break;

        default:
            // Comando desconhecido
            snprintf(resposta, BUFFER_TX_SIZE, "$,%02d,ERRO,", comando);
            break;
    }

    enviaRespostaBLE(resposta);
}

void protocoloBluetoothBlee() {
    signed int index = indexOf(bufferBleeRX, "$,");

    if(index >= 0) {
        uint8_t comando = charToByte(bufferBleeRX[index + 2]);
        comando *= 10;
        comando += charToByte(bufferBleeRX[index + 3]);

        switch(comando) {
            case 1:
                // Comando 1: Configurar modo de operação WiFi
                if(bufferBleeRX[index + 4] == '0') {
                    modoOperacaoWifi = MODO_ESTACAO;
                } else if(bufferBleeRX[index + 4] == '1') {
                    modoOperacaoWifi = MODO_AP;
                }
                break;

            case 2:
                memset(wifiSSID, 0, WIFI_SSID_SIZE);
                memset(wifiPass, 0, WIFI_PASS_SIZE);

                // Comando 2: Configurar ssid e senha do WiFi $,02,TESTE,TESTE1234,
                for(uint16_t i = index + 5; i < BUFFER_RX_SIZE; i ++) {
                    if(bufferBleeRX[i] == ',') {
                        wifiSSID[i - index - 5] = '\0';
                        index = i + 1;
                        break;
                    }

                    wifiSSID[i - index - 5] = bufferBleeRX[i];
                }

                for(uint16_t i = index; i < BUFFER_RX_SIZE; i ++) {
                    if(bufferBleeRX[i] == ',') {
                        wifiPass[i - index] = '\0';
                        index = i + 1;
                        break;
                    }
                    wifiPass[i - index] = bufferBleeRX[i];
                }

                break;

            case 3:
                // Comando 3: Configurar número do motor
                numeroMotor = charToByte(bufferBleeRX[index + 4]);
                break;

            default:
                // Comando desconhecido
                break;
        }

        respondeBluetoothBlee(comando);
    }
}