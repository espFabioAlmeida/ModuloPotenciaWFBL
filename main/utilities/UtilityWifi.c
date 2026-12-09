#include <stdio.h>
#include "inc/UtilityWifi.h"
#include "inc/global.h"
#include "inc/UtilityTCPServer.h"
#include "inc/UtilityTCPClient.h"

#include <string.h>

#include "esp_log.h"
#include "esp_wifi.h"
#include "esp_netif.h"
#include "esp_event.h"
#include "esp_err.h"

#include "esp_err.h"
#include "stdbool.h"
#include <stddef.h>
#include "nvs.h"

// Interfaces de rede
static esp_netif_t *netif_sta = NULL;
static esp_netif_t *netif_ap = NULL;

// Controle de inicialização
static bool wifi_inicializado = false;
static bool wifi_iniciado = false;

static modo_wifi_t modo_atual = WIFI_MODE_STATION_USER;
static bool reconexao_habilitada = false;

/*==============================================================================
CALLBACK DE EVENTOS
==============================================================================*/
static void wifiEventHandler(
    void *arg,
    esp_event_base_t event_base,
    int32_t event_id,
    void *event_data)
{
    if (event_base == WIFI_EVENT)
    {
        switch (event_id)
        {
            case WIFI_EVENT_STA_START:
                ESP_LOGI(TAG_WIFI, "Station iniciado");
                break;

            case WIFI_EVENT_STA_CONNECTED:
                ESP_LOGI(TAG_WIFI, "Station conectado ao roteador");
                break;

            case WIFI_EVENT_STA_DISCONNECTED:
                ESP_LOGW(TAG_WIFI, "Station desconectado");
                if (reconexao_habilitada &&
                    modo_atual == WIFI_MODE_STATION_USER)
                    {
                    ESP_LOGI(TAG_WIFI, "Tentando reconectar...");
                    esp_wifi_connect();
                    }
                break;

            case WIFI_EVENT_AP_START:
                ESP_LOGI(TAG_WIFI, "Access Point iniciado");
                break;

            case WIFI_EVENT_AP_STOP:
                ESP_LOGI(TAG_WIFI, "Access Point desligado");
                break;

            case WIFI_EVENT_AP_STACONNECTED:
                ESP_LOGI(TAG_WIFI, "Dispositivo conectado ao AP");
                break;

            case WIFI_EVENT_AP_STADISCONNECTED:
                ESP_LOGI(TAG_WIFI, "Dispositivo desconectado do AP");
                break;

            default:
                break;
        }
    }

    else if (event_base == IP_EVENT)
    {
        switch (event_id)
        {
            case IP_EVENT_STA_GOT_IP:
            {
                ip_event_got_ip_t *event =
                    (ip_event_got_ip_t *)event_data;

                ESP_LOGI(TAG_WIFI, "IP obtido: " IPSTR,
                         IP2STR(&event->ip_info.ip));

                break;
            }

            default:
                break;
        }
    }
}
/*==============================================================================
CONECTA WIFI - MODO ESTAÇÃO
==============================================================================*/
esp_err_t conectaWifi(const char *ssid, const char *senha)
{
    esp_err_t ret;

    wifi_config_t wifi_config = {0};

    // Verifica inicializacao
    if (!wifi_inicializado || !wifi_iniciado)
    {
        ESP_LOGE(TAG_WIFI, "Wi-Fi nao inicializado ou nao iniciado");
        return ESP_ERR_INVALID_STATE;
    }

    // Verifica modo de operacao
    if (modo_atual != WIFI_MODE_STATION_USER)
    {
        ESP_LOGE(TAG_WIFI, "Wi-Fi nao esta no modo Station");
        return ESP_ERR_INVALID_STATE;
    }

    // Valida parametros
    if (ssid == NULL || senha == NULL ||
        strlen(ssid) == 0 ||
        strlen(ssid) > 32 ||
        strlen(senha) < 8 ||
        strlen(senha) > 63)
    {
        ESP_LOGE(TAG_WIFI, "SSID ou senha invalidos");
        return ESP_ERR_INVALID_ARG;
    }

    // Copia SSID e senha
    memcpy(wifi_config.sta.ssid, ssid, strlen(ssid));
    memcpy(wifi_config.sta.password, senha, strlen(senha));

    // Configuracao de seguranca WPA2
    wifi_config.sta.threshold.authmode = WIFI_AUTH_WPA2_PSK;

    // Desabilita reconexao durante a reconfiguracao
    reconexao_habilitada = false;

    // Configura interface Station
    ret = esp_wifi_set_config(WIFI_IF_STA, &wifi_config);

    if (ret != ESP_OK)
    {
        ESP_LOGE(TAG_WIFI, "Erro ao configurar Station: %s",
                 esp_err_to_name(ret));
        return ret;
    }

    // Habilita reconexao automatica
    reconexao_habilitada = true;

    ESP_LOGI(TAG_WIFI, "Credenciais configuradas");
    ESP_LOGI(TAG_WIFI, "SSID: %s", ssid);

    // Solicita conexao
    ret = esp_wifi_connect();

    if (ret != ESP_OK)
    {
        ESP_LOGE(TAG_WIFI, "Erro ao iniciar conexao: %s",
                 esp_err_to_name(ret));
        return ret;
    }

    ESP_LOGI(TAG_WIFI, "Tentativa de conexao iniciada");

    return ESP_OK;
}
/*==============================================================================
CONECTA NA WIFI SALVA 
==============================================================================*/
esp_err_t iniciaWifiSalvo(void)
{
    esp_err_t ret;
    wifi_mode_t modo;
    wifi_config_t config;
    nvs_handle_t handle;

    uint8_t tipo_ip = 0;

    char ip[16];
    char gateway[16];
    char dns[16];
    char mask[16];

    // Verifica inicializacao do Wi-Fi
    if (!wifi_inicializado)
        return ESP_ERR_INVALID_STATE;

    // Consulta modo salvo no driver
    ret = esp_wifi_get_mode(&modo);
    if (ret != ESP_OK)
        return ret;

    if (modo == WIFI_MODE_STA) //Modo Station
    {
        ret = configuraModoWifi(WIFI_MODE_STATION_USER);
        if (ret != ESP_OK)
            return ret;

        // Recupera configuracao salva
        ret = esp_wifi_get_config(WIFI_IF_STA, &config);
        if (ret != ESP_OK)
            return ret;

        // Verifica se existe SSID configurado
        if (config.sta.ssid[0] == '\0')
        {
            ESP_LOGW(TAG_WIFI, "Nenhuma rede Wi-Fi configurada");
            return ESP_OK;
        }

        // Consulta tipo de configuracao IP na NVS
        ret = nvs_open("wifi_cfg", NVS_READONLY, &handle);

        if (ret == ESP_OK)
        {
            ret = nvs_get_u8(handle, "ip_tipo", &tipo_ip);
            nvs_close(handle);

            if (ret != ESP_OK && ret != ESP_ERR_NVS_NOT_FOUND)
                return ret;
        }
        else if (ret != ESP_ERR_NVS_NOT_FOUND)
        {
            return ret;
        }

        if (tipo_ip == WIFI_IP_STATIC) //IP FIXO
        {
            ret = nvs_open("wifi_cfg", NVS_READONLY, &handle);
            if (ret != ESP_OK)
                return ret;

            size_t tamanho = sizeof(ip);
            ret = nvs_get_str(handle, "ip", ip, &tamanho);

            if (ret == ESP_OK)
            {
                tamanho = sizeof(gateway);
                ret = nvs_get_str(handle, "gateway", gateway, &tamanho);
            }

            if (ret == ESP_OK)
            {
                tamanho = sizeof(dns);
                ret = nvs_get_str(handle, "dns", dns, &tamanho);
            }

            if (ret == ESP_OK)
            {
                tamanho = sizeof(mask);
                ret = nvs_get_str(handle, "mask", mask, &tamanho);
            }

            nvs_close(handle);

            if (ret != ESP_OK)
            {
                ESP_LOGE(TAG_WIFI, "Erro ao recuperar IP salvo");
                return ret;
            }

            ESP_LOGI(TAG_WIFI, "Aplicando configuracao de IP fixo");

            ret = aplicaIPFixo(ip, gateway, dns, mask);
            if (ret != ESP_OK)
                return ret;
        }
        else if (tipo_ip == WIFI_IP_DHCP)
        {
            ESP_LOGI(TAG_WIFI, "Utilizando DHCP");
        }
        else
        {
            ESP_LOGE(TAG_WIFI, "Tipo de IP salvo invalido");
            return ESP_ERR_INVALID_STATE;
        }

        // Habilita reconexao automatica
        reconexao_habilitada = true;

        // Inicia tentativa de conexao
        ret = esp_wifi_connect();

        if (ret != ESP_OK)
        {
            reconexao_habilitada = false;
            return ret;
        }

        ESP_LOGI(TAG_WIFI, "Conexao com rede salva iniciada");

        ESP_LOGI(TAG_WIFI, "Iniciando cliente TCP");
        ESP_ERROR_CHECK(iniciaClienteTCP());

        return ESP_OK;
    }


    if (modo == WIFI_MODE_AP) //Modo access point
    {
        char ip_ap[16];
        ret = configuraModoWifi(WIFI_MODE_AP_USER);
        if (ret != ESP_OK)
            return ret;

        // Consulta IP salvo na NVS
        ret = nvs_open("ap_cfg", NVS_READONLY, &handle);

        if (ret == ESP_ERR_NVS_NOT_FOUND)
        {
            ESP_LOGI(TAG_WIFI, "Nenhum IP personalizado para AP");
            ESP_LOGI(TAG_WIFI, "Utilizando IP padrao: 192.168.4.1");

            return ESP_OK;
        }

        if (ret != ESP_OK)
            return ret;

        size_t tamanho = sizeof(ip_ap);

        ret = nvs_get_str(handle, "ip", ip_ap, &tamanho);

        nvs_close(handle);

        // Verifica se existe IP salvo
        if (ret == ESP_ERR_NVS_NOT_FOUND)
        {
            ESP_LOGI(TAG_WIFI, "Nenhum IP personalizado para AP");
            ESP_LOGI(TAG_WIFI, "Utilizando IP padrao: 192.168.4.1");

            return ESP_OK;
        }

        if (ret != ESP_OK)
            return ret;

        // Aplica IP salvo
        ret = aplicaIPAP(ip_ap, "255.255.255.0");

        if (ret != ESP_OK)
            return ret;

        ESP_LOGI(TAG_WIFI, "AP iniciado com IP salvo");

        ESP_LOGI(TAG_WIFI, "Iniciando servidor TCP");
        ESP_ERROR_CHECK(iniciaServidorTCP());

        return ESP_OK;
    }

    return ESP_ERR_INVALID_STATE;
}
/*==============================================================================
LEITURA DO SSID CONFIGURADO - MODO ESTAÇÃO
==============================================================================*/
esp_err_t obtemSSIDConfigurado(char *ssid, size_t tamanho)
{
    wifi_config_t wifi_config = {0};

    if (ssid == NULL || !wifi_inicializado)
        return ESP_ERR_INVALID_ARG;

    if (modo_atual != WIFI_MODE_STATION_USER)
        return ESP_ERR_INVALID_STATE;

    if (tamanho < sizeof(wifi_config.sta.ssid) + 1)
        return ESP_ERR_INVALID_ARG;

    esp_err_t ret = esp_wifi_get_config(
        WIFI_IF_STA,
        &wifi_config
    );

    if (ret != ESP_OK)
        return ret;

    memcpy(ssid, wifi_config.sta.ssid,
           sizeof(wifi_config.sta.ssid));

    ssid[sizeof(wifi_config.sta.ssid)] = '\0';

    return ESP_OK;
}
/*==============================================================================
CONFIGURA MODO WIFI
==============================================================================*/
esp_err_t configuraModoWifi(modo_wifi_t modo)
{
    esp_err_t ret;

    // Verifica se o modulo foi inicializado
    if (!wifi_inicializado)
    {
        ESP_LOGE(TAG_WIFI, "Wi-Fi ainda nao foi inicializado");
        return ESP_ERR_INVALID_STATE;
    }

    // Valida o modo solicitado
    if (modo != WIFI_MODE_STATION_USER &&
        modo != WIFI_MODE_AP_USER)
    {
        ESP_LOGE(TAG_WIFI, "Modo Wi-Fi invalido");
        return ESP_ERR_INVALID_ARG;
    }

    // Se ja estiver iniciado, para o driver
    if (wifi_iniciado)
    {
        ret = esp_wifi_stop();

        if (ret != ESP_OK)
        {
            ESP_LOGE(TAG_WIFI, "Erro ao parar Wi-Fi: %s",
                     esp_err_to_name(ret));
            return ret;
        }

        wifi_iniciado = false;
    }

    // Seleciona o modo de funcionamento
    wifi_mode_t modo_esp;

    if (modo == WIFI_MODE_STATION_USER)
    {
        modo_esp = WIFI_MODE_STA;
        ESP_LOGI(TAG_WIFI, "Selecionando modo Station");
    }
    else
    {
        modo_esp = WIFI_MODE_AP;
        ESP_LOGI(TAG_WIFI, "Selecionando modo Access Point");
    }

    ret = esp_wifi_set_mode(modo_esp);

    if (ret != ESP_OK)
    {
        ESP_LOGE(TAG_WIFI, "Erro ao configurar modo Wi-Fi: %s",
                 esp_err_to_name(ret));
        return ret;
    }

    // Inicia o driver Wi-Fi
    ret = esp_wifi_start();

    if (ret != ESP_OK)
    {
        ESP_LOGE(TAG_WIFI, "Erro ao iniciar Wi-Fi: %s",
                 esp_err_to_name(ret));
        return ret;
    }

    wifi_iniciado = true;
    modo_atual = modo;

    ESP_LOGI(TAG_WIFI, "Modo Wi-Fi configurado com sucesso");

    return ESP_OK;
}
/*==============================================================================
LEITURA DO MODO WIFI
==============================================================================*/
esp_err_t obtemModoWifi(modo_wifi_t *modo)
{
    wifi_mode_t modo_esp;

    if (modo == NULL || !wifi_inicializado)
        return ESP_ERR_INVALID_ARG;

    esp_err_t ret = esp_wifi_get_mode(&modo_esp);

    if (ret != ESP_OK)
        return ret;

    if (modo_esp == WIFI_MODE_STA)
    {
        *modo = WIFI_MODE_STATION_USER;
    }
    else if (modo_esp == WIFI_MODE_AP)
    {
        *modo = WIFI_MODE_AP_USER;
    }
    else
    {
        return ESP_ERR_INVALID_STATE;
    }

    return ESP_OK;
}
/*==============================================================================
APLICA IF FIXO - MODO ESTAÇÃO
==============================================================================*/
esp_err_t aplicaIPFixo(
    const char *ip,
    const char *gateway,
    const char *dns,
    const char *mask)
{
    esp_err_t ret;

    esp_netif_ip_info_t ip_info = {0};
    esp_netif_dns_info_t dns_info = {0};
    esp_netif_dhcp_status_t dhcp_status;

    if (!wifi_inicializado ||
        modo_atual != WIFI_MODE_STATION_USER ||
        netif_sta == NULL)
    {
        return ESP_ERR_INVALID_STATE;
    }

    if (ip == NULL || gateway == NULL ||
        dns == NULL || mask == NULL)
    {
        return ESP_ERR_INVALID_ARG;
    }

    ret = esp_netif_str_to_ip4(ip, &ip_info.ip);
    if (ret != ESP_OK)
        return ret;

    ret = esp_netif_str_to_ip4(gateway, &ip_info.gw);
    if (ret != ESP_OK)
        return ret;

    ret = esp_netif_str_to_ip4(mask, &ip_info.netmask);
    if (ret != ESP_OK)
        return ret;

    esp_ip4_addr_t dns_ip;

    ret = esp_netif_str_to_ip4(dns, &dns_ip);
    if (ret != ESP_OK)
        return ret;

    ret = esp_netif_dhcpc_get_status(netif_sta, &dhcp_status);

    if (ret != ESP_OK)
        return ret;

    switch (dhcp_status)
    {
        case ESP_NETIF_DHCP_STARTED:
        case ESP_NETIF_DHCP_INIT:
            ret = esp_netif_dhcpc_stop(netif_sta);

            if (ret != ESP_OK)
                return ret;

            break;
     
        case ESP_NETIF_DHCP_STOPPED:
            // DHCP ja esta parado ou ainda nao foi iniciado
            break;

        default:
            return ESP_FAIL;
    }

    ret = esp_netif_set_ip_info(netif_sta, &ip_info);
    if (ret != ESP_OK)
        return ret;

    dns_info.ip.u_addr.ip4.addr = dns_ip.addr;
    dns_info.ip.type = ESP_IPADDR_TYPE_V4;

    ret = esp_netif_set_dns_info(
        netif_sta,
        ESP_NETIF_DNS_MAIN,
        &dns_info
    );

    if (ret != ESP_OK)
        return ret;

    ESP_LOGI(TAG_WIFI, "IP fixo aplicado: %s", ip);

    return ESP_OK;
}
/*==============================================================================
CONFIGURA E SALVA IP FIXO - MODO ESTAÇÃO
==============================================================================*/
esp_err_t configuraIP(
    const char *ip,
    const char *gateway,
    const char *dns,
    const char *mask)
{
    esp_err_t ret;

    ret = aplicaIPFixo(ip, gateway, dns, mask);

    if (ret != ESP_OK)
        return ret;

    ret = salvaIPFixoNVS(ip, gateway, dns, mask);

    if (ret != ESP_OK)
    {
        ESP_LOGE(TAG_WIFI, "Erro ao salvar IP na NVS: %s",
                 esp_err_to_name(ret));
        return ret;
    }

    ESP_LOGI(TAG_WIFI, "Configuracao IP fixo salva");
    ESP_LOGI(TAG_WIFI, "IP: %s", ip);
    ESP_LOGI(TAG_WIFI, "Gateway: %s", gateway);
    ESP_LOGI(TAG_WIFI, "DNS: %s", dns);
    ESP_LOGI(TAG_WIFI, "Mascara: %s", mask);

    return ESP_OK;
}
/*==============================================================================
ACIONA MODO DHCP - MODO ESTAÇÃO
==============================================================================*/
esp_err_t configuraDHCP(void)
{
    esp_err_t ret;

    esp_netif_dhcp_status_t dhcp_status;

    // Verifica modo de operacao
    if (!wifi_inicializado ||
        modo_atual != WIFI_MODE_STATION_USER ||
        netif_sta == NULL)
    {
        ESP_LOGE(TAG_WIFI, "Wi-Fi nao esta no modo Station");
        return ESP_ERR_INVALID_STATE;
    }

    // Consulta estado atual do DHCP
    ret = esp_netif_dhcpc_get_status(netif_sta, &dhcp_status);

    if (ret != ESP_OK)
        return ret;

    // Verifica se ja esta habilitado
    if (dhcp_status == ESP_NETIF_DHCP_STARTED)
    {
        ESP_LOGI(TAG_WIFI, "DHCP ja esta habilitado");
        return ESP_OK;
    }

    // Inicia cliente DHCP
    ret = esp_netif_dhcpc_start(netif_sta);

    if (ret != ESP_OK)
    {
        ESP_LOGE(TAG_WIFI, "Erro ao iniciar DHCP: %s",
                 esp_err_to_name(ret));
        return ret;
    }

    salvaDHCPNVS();
    ESP_LOGI(TAG_WIFI, "Cliente DHCP habilitado");

    return ESP_OK;
}
/*==============================================================================
INICIALIZAÇÃO DA WIFI
==============================================================================*/
esp_err_t inicializaWifi(void)
{
    if (wifi_inicializado)
    {
        ESP_LOGW(TAG_WIFI, "Wi-Fi ja inicializado");
        return ESP_OK;
    }

    esp_err_t ret;

    // Inicializa TCP/IP
    ret = esp_netif_init();

    if (ret != ESP_OK && ret != ESP_ERR_INVALID_STATE)
        return ret;

    // Inicializa Event Loop
    ret = esp_event_loop_create_default();

    if (ret != ESP_OK && ret != ESP_ERR_INVALID_STATE)
        return ret;

    // Cria interfaces de rede
    netif_sta = esp_netif_create_default_wifi_sta();
    netif_ap = esp_netif_create_default_wifi_ap();

    if (netif_sta == NULL || netif_ap == NULL)
    {
        ESP_LOGI(TAG_WIFI, "Erro ao criar interfaces de rede");
        return ESP_FAIL;
    }

    // Configuracao padrao do driver
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();

    ret = esp_wifi_init(&cfg);

    if (ret != ESP_OK)
        return ret;

    // Registro dos eventos Wi-Fi
    ret = esp_event_handler_register(
        WIFI_EVENT,
        ESP_EVENT_ANY_ID,
        &wifiEventHandler,
        NULL
    );

    if (ret != ESP_OK)
        return ret;

    // Registro dos eventos IP
    ret = esp_event_handler_register(
        IP_EVENT,
        IP_EVENT_STA_GOT_IP,
        &wifiEventHandler,
        NULL
    );

    if (ret != ESP_OK)
        return ret;

    // Armazenamento das configuracoes na Flash/NVS
    ret = esp_wifi_set_storage(WIFI_STORAGE_FLASH);

    if (ret != ESP_OK)
        return ret;

    wifi_inicializado = true;

    ESP_LOGI(TAG_WIFI, "Modulo Wi-Fi inicializado");

    return ESP_OK;
}
/*==============================================================================
OBTEM IP
==============================================================================*/
esp_err_t obtemIP(char *ip, char *gateway, char *mask)
{
    if (ip == NULL || gateway == NULL || mask == NULL)
    {
        return ESP_ERR_INVALID_ARG;
    }

    if (!wifi_inicializado)
    {
        ESP_LOGE(TAG_WIFI, "Wi-Fi ainda nao foi inicializado");
        return ESP_ERR_INVALID_STATE;
    }

    esp_netif_t *netif =
        modo_atual == WIFI_MODE_STATION_USER ? netif_sta : netif_ap;
    if (netif == NULL)
    {
        ESP_LOGE(TAG_WIFI, "Interface de rede indisponivel");
        return ESP_ERR_INVALID_STATE;
    }

    esp_netif_ip_info_t ip_info;
    esp_err_t ret = esp_netif_get_ip_info(netif, &ip_info);
    if (ret != ESP_OK)
    {
        ESP_LOGE(TAG_WIFI, "Erro ao obter configuracao IP: %s",
                 esp_err_to_name(ret));
        return ret;
    }

    snprintf(ip, 16, IPSTR, IP2STR(&ip_info.ip));
    snprintf(gateway, 16, IPSTR, IP2STR(&ip_info.gw));
    snprintf(mask, 16, IPSTR, IP2STR(&ip_info.netmask));

    return ESP_OK;
}
/*==============================================================================
VERIFICA A CONEXAO WIFI - MODO ESTAÇÃO
==============================================================================*/
esp_err_t verificaConexaoWifi(bool *conectado)
{
    wifi_ap_record_t ap_info;

    if (conectado == NULL || !wifi_inicializado)
        return ESP_ERR_INVALID_ARG;

    if (modo_atual != WIFI_MODE_STATION_USER)
        return ESP_ERR_INVALID_STATE;

    *conectado = false;

    esp_err_t ret = esp_wifi_sta_get_ap_info(&ap_info);

    if (ret == ESP_OK)
    {
        *conectado = true;
        return ESP_OK;
    }

    if (ret == ESP_ERR_WIFI_NOT_CONNECT)
    {
        return ESP_OK;
    }

    ESP_LOGE(TAG_WIFI, "Erro ao verificar conexao Wi-Fi: %s",
                 esp_err_to_name(ret));

    return ret;
}
/*==============================================================================
SALVA IP FIXO NA NVS - MODO ESTAÇÃO
==============================================================================*/
esp_err_t salvaIPFixoNVS(
    const char *ip,
    const char *gateway,
    const char *dns,
    const char *mask)
{
    nvs_handle_t handle;
    esp_err_t ret;

    ret = nvs_open("wifi_cfg", NVS_READWRITE, &handle);
    if (ret != ESP_OK)
        return ret;

    ret = nvs_set_u8(handle, "ip_tipo", WIFI_IP_STATIC);

    if (ret == ESP_OK)
        ret = nvs_set_str(handle, "ip", ip);

    if (ret == ESP_OK)
        ret = nvs_set_str(handle, "gateway", gateway);

    if (ret == ESP_OK)
        ret = nvs_set_str(handle, "dns", dns);

    if (ret == ESP_OK)
        ret = nvs_set_str(handle, "mask", mask);

    if (ret == ESP_OK)
        ret = nvs_commit(handle);

    nvs_close(handle);

    return ret;
}
/*==============================================================================
SALVA DHCP NA NVS - MODO ESTAÇÃO
==============================================================================*/
esp_err_t salvaDHCPNVS(void)
{
    nvs_handle_t handle;
    esp_err_t ret;

    ret = nvs_open("wifi_cfg", NVS_READWRITE, &handle);
    if (ret != ESP_OK)
        return ret;

    ret = nvs_set_u8(handle, "ip_tipo", WIFI_IP_DHCP);

    if (ret == ESP_OK)
        ret = nvs_commit(handle);

    nvs_close(handle);

    return ret;
}
/*==============================================================================
CONFIGURA REDE - ACCESS POINT
==============================================================================*/
esp_err_t configuraAP(const char *ssid, const char *senha)
{
    esp_err_t ret;
    wifi_config_t config = {0};

    // Verifica inicializacao e modo de operacao
    if (!wifi_inicializado ||
        modo_atual != WIFI_MODE_AP_USER)
    {
        ESP_LOGE(TAG_WIFI, "Wi-Fi nao esta no modo AP");
        return ESP_ERR_INVALID_STATE;
    }

    // Valida parametros
    if (ssid == NULL || senha == NULL)
        return ESP_ERR_INVALID_ARG;

    size_t tamanho_ssid = strlen(ssid);
    size_t tamanho_senha = strlen(senha);

    if (tamanho_ssid == 0 || tamanho_ssid > 32)
        return ESP_ERR_INVALID_ARG;

    if (tamanho_senha < 8 || tamanho_senha > 63)
        return ESP_ERR_INVALID_ARG;

    // Configura SSID e senha
    memcpy(config.ap.ssid, ssid, tamanho_ssid);
    memcpy(config.ap.password, senha, tamanho_senha);

    config.ap.ssid_len = tamanho_ssid;
    config.ap.channel = 1;
    config.ap.max_connection = 4;
    config.ap.authmode = WIFI_AUTH_WPA2_PSK;

    config.ap.pmf_cfg.required = false;

    // Aplica configuracao
    ret = esp_wifi_set_config(WIFI_IF_AP, &config);

    if (ret != ESP_OK)
    {
        ESP_LOGE(TAG_WIFI, "Erro ao configurar AP: %s",
                 esp_err_to_name(ret));
        return ret;
    }

    ESP_LOGI(TAG_WIFI, "Access Point configurado");
    ESP_LOGI(TAG_WIFI, "SSID: %s", ssid);

    return ESP_OK;
}
/*==============================================================================
CONFIGURA IP - ACCESS POINT
==============================================================================*/
esp_err_t aplicaIPAP(const char *ip, const char *mask)
{
    esp_err_t ret;
    esp_netif_ip_info_t ip_info = {0};
    esp_netif_dhcp_status_t dhcp_status;

    // Verifica modo de operacao
    if (!wifi_inicializado ||
        modo_atual != WIFI_MODE_AP_USER ||
        netif_ap == NULL)
    {
        ESP_LOGE(TAG_WIFI, "Wi-Fi nao esta no modo AP");
        return ESP_ERR_INVALID_STATE;
    }

    // Valida parametros
    if (ip == NULL || mask == NULL)
        return ESP_ERR_INVALID_ARG;

    // Converte IP
    ret = esp_netif_str_to_ip4(ip, &ip_info.ip);
    if (ret != ESP_OK)
        return ret;

    // Gateway sera o proprio ESP32
    ip_info.gw = ip_info.ip;

    // Converte mascara
    ret = esp_netif_str_to_ip4(mask, &ip_info.netmask);
    if (ret != ESP_OK)
        return ret;

    // Consulta estado do servidor DHCP
    ret = esp_netif_dhcps_get_status(netif_ap, &dhcp_status);

    if (ret != ESP_OK)
        return ret;

    // Garante que DHCP esteja parado
    switch (dhcp_status)
    {
        case ESP_NETIF_DHCP_STARTED:
        case ESP_NETIF_DHCP_INIT:

            ret = esp_netif_dhcps_stop(netif_ap);

            if (ret != ESP_OK)
                return ret;

            break;

        case ESP_NETIF_DHCP_STOPPED:

            break;

        default:

            return ESP_FAIL;
    }

    // Aplica IP, gateway e mascara
    ret = esp_netif_set_ip_info(netif_ap, &ip_info);

    if (ret != ESP_OK)
    {
        ESP_LOGE(TAG_WIFI, "Erro ao configurar IP do AP: %s",
                 esp_err_to_name(ret));

        return ret;
    }

    // Reinicia servidor DHCP
    ret = esp_netif_dhcps_start(netif_ap);

    if (ret != ESP_OK)
    {
        ESP_LOGE(TAG_WIFI, "Erro ao iniciar DHCP server: %s",
                 esp_err_to_name(ret));

        return ret;
    }

    ESP_LOGI(TAG_WIFI, "IP do AP configurado");
    ESP_LOGI(TAG_WIFI, "IP: %s", ip);
    ESP_LOGI(TAG_WIFI, "Gateway: %s", ip);
    ESP_LOGI(TAG_WIFI, "Mascara: %s", mask);

    return ESP_OK;
}
/*==============================================================================
SALVA E CONFIGURA FAIXA DE IP - ACCESS POINT
==============================================================================*/
esp_err_t configuraIPAP(const char *ip , const char *mask)
{
    esp_err_t ret;
    nvs_handle_t handle;

    if (ip == NULL)
        return ESP_ERR_INVALID_ARG;

    // Aplica configuracao
    ret = aplicaIPAP(ip, mask);

    if (ret != ESP_OK)
        return ret;

    // Salva na NVS
    ret = nvs_open("ap_cfg", NVS_READWRITE, &handle);

    if (ret != ESP_OK)
        return ret;

    ret = nvs_set_str(handle, "ip", ip);

    if (ret == ESP_OK)
        ret = nvs_commit(handle);

    nvs_close(handle);

    if (ret != ESP_OK)
    {
        ESP_LOGE(TAG_WIFI, "Erro ao salvar IP do AP: %s",
                 esp_err_to_name(ret));
        return ret;
    }

    ESP_LOGI(TAG_WIFI, "IP do AP salvo na NVS: %s", ip);

    return ESP_OK;
}