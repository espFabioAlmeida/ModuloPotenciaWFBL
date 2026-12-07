#ifndef UTILITY_WIFI_H
#define UTILITY_WIFI_H

#include "esp_err.h"

typedef enum
{
    WIFI_MODE_STATION_USER = 1,
    WIFI_MODE_AP_USER = 2

} modo_wifi_t;

typedef enum {
    WIFI_IP_DHCP,
    WIFI_IP_STATIC
} ip_type_t;

esp_err_t inicializaWifi(void);

esp_err_t iniciaWifiSalvo(void);

esp_err_t configuraModoWifi(modo_wifi_t modo);

esp_err_t conectaWifi(const char *ssid, const char *senha);

esp_err_t criaRedeWifi(const char *ssid, const char *senha);

esp_err_t obtemIP(char *ip, char *gateway, char *mask);

esp_err_t configuraIP(
    const char *ip,
    const char *gateway,
    const char *dns,
    const char *mask
);

esp_err_t aplicaIPFixo(
    const char *ip,
    const char *gateway,
    const char *dns,
    const char *mask);

esp_err_t configuraDHCP(void);

esp_err_t obtemModoWifi(modo_wifi_t *modo);

esp_err_t obtemSSIDConfigurado(char *ssid, size_t tamanho);

esp_err_t verificaConexaoWifi(bool *conectado);

esp_err_t salvaIPFixoNVS(
    const char *ip,
    const char *gateway,
    const char *dns,
    const char *mask);

esp_err_t salvaDHCPNVS(void);

esp_err_t configuraAP(const char *ssid, const char *senha);

esp_err_t aplicaIPAP(const char *ip, const char *mask);

esp_err_t configuraIPAP(const char *ip, const char *mask);



#endif