#include "inc/UtilityTCPClient.h"
#include "inc/UtilityWifi.h"
#include "inc/SubrotinasProtocoloTCP.h"
#include "inc/global.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "lwip/sockets.h"
#include "lwip/inet.h"

#include "esp_log.h"
#include "esp_err.h"

#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include <errno.h>
#include <unistd.h>
#include <sys/time.h>

#define TCP_BUFFER_SIZE 64
#define TCP_TEMPO_RECONEXAO_MS 3000

static bool clienteTCPIniciado = false;

/*==============================================================================
ENVIA MENSAGEM TCP
==============================================================================*/
static bool enviaMensagemTCP(int socketCliente, const char *mensagem)
{
    size_t tamanho = strlen(mensagem);
    size_t enviado = 0;

    while (enviado < tamanho)
    {
        int ret = send(socketCliente,
                       mensagem + enviado,
                       tamanho - enviado,
                       0);

        // Timeout de recebimento: 2 segundos
        struct timeval timeout;
        timeout.tv_sec = 2;
        timeout.tv_usec = 0;

        setsockopt(socketCliente,
                SOL_SOCKET,
                SO_RCVTIMEO,
                &timeout,
                sizeof(timeout));

        if (ret <= 0)
        {
            ESP_LOGE(TAG_TCP, "Erro ao enviar mensagem TCP");
            return false;
        }

        enviado += ret;
    }

    return true;
}
/*==============================================================================
RECEBE RESPOSTA TCP ATÉ CRLF
==============================================================================*/
static bool recebeRespostaTCP(int socketCliente,
                               char *buffer,
                               size_t tamanhoBuffer)
{
    size_t posicao = 0;
    //uint8_t contadorVirgulas = 0;
    char caractere;

    while (posicao < tamanhoBuffer - 1)
    {
        int ret = recv(socketCliente, &caractere, 1, 0);

        if (ret <= 0)
        {
            ESP_LOGE(TAG_TCP,
                     "Erro ou timeout no recebimento. Retorno: %d, errno: %d",
                     ret, errno);
            return false;
        }

        buffer[posicao++] = caractere;

        if(caractere == '\n')
        {
            buffer[posicao] = '\0';
            return true;
        }
    }

    ESP_LOGE(TAG_TCP, "Resposta excedeu o tamanho do buffer");
    return false;
}

/*==============================================================================
TAREFA CLIENTE TCP
==============================================================================*/
static void taskClienteTCPCliente(void *pvParameters)
{
    char ip[16];
    char gateway[16];
    char mask[16];

    char mensagem[TCP_BUFFER_SIZE];
    char resposta[TCP_BUFFER_SIZE];

    while (1)
    {
        // Obtém o gateway da estação (IP do AP)
        esp_err_t err = obtemIP(ip, gateway, mask);

        if (err != ESP_OK)
        {
            ESP_LOGW(TAG_TCP, "Nao foi possivel obter o gateway");
            vTaskDelay(pdMS_TO_TICKS(TCP_TEMPO_RECONEXAO_MS));
            continue;
        }

        // Cria socket TCP
        int socketCliente = socket(AF_INET, SOCK_STREAM, IPPROTO_IP);

        if (socketCliente < 0)
        {
            ESP_LOGE(TAG_TCP, "Erro ao criar socket: %d", errno);
            vTaskDelay(pdMS_TO_TICKS(TCP_TEMPO_RECONEXAO_MS));
            continue;
        }

        // Configura endereço do AP
        struct sockaddr_in enderecoAP = {
            .sin_family = AF_INET,
            .sin_port = htons(TCP_CLIENT_PORT)
        };

        inet_pton(AF_INET, gateway, &enderecoAP.sin_addr);

        ESP_LOGI(TAG_TCP, "Conectando ao AP: %s", gateway);

        // Conecta ao servidor
        if (connect(socketCliente,
                    (struct sockaddr *)&enderecoAP,
                    sizeof(enderecoAP)) < 0)
        {
            ESP_LOGW(TAG_TCP, "Falha na conexao TCP: %d", errno);

            close(socketCliente);

            vTaskDelay(pdMS_TO_TICKS(TCP_TEMPO_RECONEXAO_MS));
            continue;
        }

        ESP_LOGI(TAG_TCP, "Conectado ao AP!");

        // Comunicação periódica
        while (1)
        {
            // Monta requisição da estação
            snprintf(mensagem,
                     sizeof(mensagem),
                     "$,02,%u,%u,\r\n",
                     numeroMotor,
                     frequenciaMotorLocal);

            // Envia requisição
            if (!enviaMensagemTCP(socketCliente, mensagem))
            {
                break;
            }

            ESP_LOGI(TAG_TCP, "Enviado: %s", mensagem);

            // Recebe resposta do AP
            if (!recebeRespostaTCP(socketCliente,
                                   resposta,
                                   sizeof(resposta)))
            {
                break;
            }

            ESP_LOGI(TAG_TCP, "Resposta AP: %s", resposta);
            processaMensagemTCPClient(resposta);
            flagLedCOM = true;
            contadorTimeoutSTA = 0;

            vTaskDelay(pdMS_TO_TICKS(TCP_INTERVALO_REQUISICAO_MS));
        }

        ESP_LOGW(TAG_TCP, "Conexao TCP encerrada. Tentando reconectar...");

        close(socketCliente);

        vTaskDelay(pdMS_TO_TICKS(TCP_TEMPO_RECONEXAO_MS));
    }
}


/*==============================================================================
INICIA CLIENTE TCP
==============================================================================*/
esp_err_t iniciaClienteTCP(void)
{
    if (clienteTCPIniciado)
    {
        return ESP_ERR_INVALID_STATE;
    }

    BaseType_t resultado = xTaskCreate(
        taskClienteTCPCliente,
        "taskClienteTCP",
        4096,
        NULL,
        5,
        NULL
    );

    if (resultado != pdPASS)
    {
        ESP_LOGE(TAG_TCP, "Erro ao criar tarefa TCP");
        return ESP_FAIL;
    }

    clienteTCPIniciado = true;

    ESP_LOGI(TAG_TCP, "Cliente TCP iniciado");

    return ESP_OK;
}