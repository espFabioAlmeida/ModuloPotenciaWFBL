#include <stdio.h>
#include "inc/global.h"
#include "inc/Utils.h"
#include "inc/UtilityBlee.h"
#include "inc/UtilityWifi.h"
#include "inc/UtilityPWM.h"

static char ip[16], gateway[16], mask[16], dns[16];

modo_wifi_t leituraModoWifi = WIFI_MODE_STATION_USER;
char leituraSSIDConfigurado[WIFI_SSID_SIZE];
bool leituraConexaoWifi = false;

void respondeBluetoothBlee(uint8_t comando) {
    char resposta[BUFFER_TX_SIZE];

    switch(comando) {
        case 1:
            // Comando 1: Configurar modo de operação WiFi
            snprintf(resposta, BUFFER_TX_SIZE, "$,%02d,%d,", comando, modoOperacaoWifi);
            break;

        case 2:
            // Comando 2: Configurar ssid e senha do WiFi
            ESP_LOGI(TAG_BLE, "SSID: %s", wifiSSID);
            ESP_LOGI(TAG_BLE, "PASSWORD: %s", wifiPass);
            snprintf(resposta, BUFFER_TX_SIZE, "$,%02d,%s,%s,", comando, wifiSSID, wifiPass);
            break;

        case 3:
            // Comando 3: Configurar número do motor
            snprintf(resposta, BUFFER_TX_SIZE, "$,%02d,%d,", comando, numeroMotor);
            break;

        case 4: //Comando 4: Obter IP, Gateway, Máscara e DNS
            snprintf(resposta, BUFFER_TX_SIZE, "$,%02d,%s,%s,%s,%s,", comando, ip, gateway, mask, dns);
            break;

        case 5: //Comando 5: Configurar IP, Gateway, Máscara e DNS
        case 10: //Comando 10: Configurar IP  do Access Point
            snprintf(resposta, BUFFER_TX_SIZE, "$,%02d,OK,", comando);
            break;

        case 6: //Comando 6: Configurar DHCP
            snprintf(resposta, BUFFER_TX_SIZE, "$,%02d,OK,", comando);
            break;

        case 7: // Comando 7: Obter modo de operação WiFi
            snprintf(resposta, BUFFER_TX_SIZE, "$,%02d,%d,", comando, leituraModoWifi);
            break;

        case 8: // Comando 8: Obter SSID configurado
            snprintf(resposta, BUFFER_TX_SIZE, "$,%02d,%s,", comando, leituraSSIDConfigurado);
            break;

        case 9: // Comando 9: Obter status da conexão WiFi
            if(leituraConexaoWifi) {
                snprintf(resposta, BUFFER_TX_SIZE, "$,%02d,CONNECTED,", comando);
            } else {
                snprintf(resposta, BUFFER_TX_SIZE, "$,%02d,DISCONNECTED,", comando);
            }          
            break;

        case 11: // Comando 11: Leitura do numero do motor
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
        uint8_t i = 0;
        uint8_t j = 0;
        comando *= 10;
        comando += charToByte(bufferBleeRX[index + 3]);

        switch(comando) {
            case 1:
                // Comando 1: Configurar modo de operação WiFi
                if(bufferBleeRX[index + 5] == '1') {
                    modoOperacaoWifi = WIFI_MODE_STATION_USER;
                } else if(bufferBleeRX[index + 5] == '2') {
                    modoOperacaoWifi = WIFI_MODE_AP_USER;
                }
                configuraModoWifi(modoOperacaoWifi);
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

                if(modo_atual == WIFI_MODE_STATION_USER)
                    ESP_ERROR_CHECK(conectaWifi(wifiSSID, wifiPass));
                else if(modo_atual == WIFI_MODE_AP_USER)
                    ESP_ERROR_CHECK(configuraAP(wifiSSID, wifiPass));

                break;

            case 3:
                // Comando 3: Configurar número do motor
                numeroMotor = charToByte(bufferBleeRX[index + 5]);
                salvaNumeroMotor();
                break;

            case 4:
                // Comando 4: Obter IP, Gateway e Máscara
                ESP_ERROR_CHECK(obtemIP(ip, gateway, mask));
                break;

            case 5:
                //Comando 5: Configurar IP, Gateway, Máscara e DNS $,05,192.268.1.100,192.168.1.1,255.255.255.0,8.8.8.8,\r\n
                char ip[16], gateway[16], mask[16], dns[16];        
                uint8_t campo = 0;

                for(i = index + 5; i < BUFFER_RX_SIZE; i++) {
                    if(bufferBleeRX[i] == ',') {
                        if(campo == 0) {
                            ip[j] = '\0';
                        } else if(campo == 1) {
                            gateway[j] = '\0';
                        } else if(campo == 2) {
                            mask[j] = '\0';
                        } else if(campo == 3) {
                            dns[j] = '\0';
                        }
                        campo++;
                        j = 0;
                        continue;
                    }

                    if(campo == 0) {
                        ip[j++] = bufferBleeRX[i];
                    } else if(campo == 1) {
                        gateway[j++] = bufferBleeRX[i];
                    } else if(campo == 2) {
                        mask[j++] = bufferBleeRX[i];
                    } else if(campo == 3) {
                        dns[j++] = bufferBleeRX[i];
                    }
                }

                ESP_ERROR_CHECK(configuraIP(ip, gateway, dns, mask));
                break;

            case 6: 
                //Comando 6: Configurar DHCP $,06,\r\n
                ESP_ERROR_CHECK(configuraDHCP());
                break;

            case 7:
                // Comando 7: Obter modo de operação WiFi
                ESP_ERROR_CHECK(obtemModoWifi(&leituraModoWifi));
                break;

            case 8:
                // Comando 8: Obter SSID configurado
                ESP_ERROR_CHECK(obtemSSIDConfigurado(leituraSSIDConfigurado, WIFI_SSID_SIZE));
                break;

            case 9:
                // Comando 9: Obter status da conexão WiFi
                ESP_ERROR_CHECK(verificaConexaoWifi(&leituraConexaoWifi));
                break;      

            case 10:
                // Comando 10: Configurar IP e Máscara do Access Point
                char ipAP[16];
                for(i = index + 5; i < BUFFER_RX_SIZE; i++) {
                    if(bufferBleeRX[i] == ',') {
                        ipAP[j] = '\0';
                        j = 0;
                        break;
                    }
                    ipAP[j++] = bufferBleeRX[i];
                }

                ESP_ERROR_CHECK(configuraIPAP(ipAP, "255.255.255.0"));
                break;

            case 11:
                //Comando 11: Leitura do numero do motor
                break;

            default:
                // Comando desconhecido
                break;
        }

        respondeBluetoothBlee(comando);
    }
}