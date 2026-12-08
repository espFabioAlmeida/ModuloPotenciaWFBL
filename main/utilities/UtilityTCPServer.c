#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "esp_log.h"
#include "esp_err.h"

#include "lwip/sockets.h"
#include "lwip/inet.h"

#include "inc/UtilityTCPServer.h"
#include "inc/SubrotinasProtocoloTCP.h"
#include "inc/global.h"

typedef struct
{
    int socket;
    char ip[16];
} tcpCliente_t;


// Cinco vagas: quatro motores + celular
static tcpCliente_t clientesTCP[TCP_MAX_CLIENTS] =
{
    {.socket = -1},
    {.socket = -1},
    {.socket = -1},
    {.socket = -1},
    {.socket = -1}
};

/*=====================================================
Tarefa responsável por enviar dados para cada cliente
=====================================================*/
static esp_err_t tcpEnviaResposta(int socket, const char *mensagem)
{
    int tamanho = strlen(mensagem);
    int enviado = 0;

    while (enviado < tamanho)
    {
        int ret = send(
            socket,
            mensagem + enviado,
            tamanho - enviado,
            0
        );

        if (ret < 0)
        {
            ESP_LOGE(TAG_TCP, "Erro ao enviar resposta: errno=%d", errno);
            return ESP_FAIL;
        }

        enviado += ret;
    }

    return ESP_OK;
}
/*=====================================================
Tarefa responsável por receber dados de cada cliente
=====================================================*/
static void taskClienteTCP(void *pvParameters)
{
    tcpCliente_t *cliente = (tcpCliente_t *)pvParameters;

    char buffer[128];
    char resposta[128];

    ESP_LOGI(TAG_TCP, "Cliente conectado: %s", cliente->ip);

    while (1)
    {
        int recebido = recv(
            cliente->socket,
            buffer,
            sizeof(buffer) - 1,
            0
        );

        if (recebido > 0)
        {
            buffer[recebido] = '\0';

            ESP_LOGI(
                TAG_TCP,
                "Recebido de %s (%d bytes): %s",
                cliente->ip,
                recebido,
                buffer
            );

            //TODO: INTERPRETAR PACOTE E RETORNAR A RESPOSTA PARA O CLIENTE
            processaMensagemTCPServer(buffer, resposta);
            tcpEnviaResposta(cliente->socket, resposta);
        }
        else if (recebido == 0)
        {
            ESP_LOGW(TAG_TCP, "Cliente desconectado: %s", cliente->ip);
            break;
        }
        else
        {
            ESP_LOGW(
                TAG_TCP,
                "Erro de recepcao de %s: errno=%d",
                cliente->ip,
                errno
            );
            break;
        }
    }

    shutdown(cliente->socket, SHUT_RDWR);
    close(cliente->socket);

    cliente->socket = -1;

    ESP_LOGI(TAG_TCP, "Conexao encerrada: %s", cliente->ip);

    vTaskDelete(NULL);
}

/*=====================================================
Tarefa principal do servidor TCP
=====================================================*/
static void taskServidorTCP(void *pvParameters)
{
    struct sockaddr_in enderecoServidor;

    int socketServidor = socket(AF_INET, SOCK_STREAM, IPPROTO_IP);

    if (socketServidor < 0)
    {
        ESP_LOGE(TAG_TCP, "Erro ao criar socket: errno=%d", errno);
        vTaskDelete(NULL);
        return;
    }

    // Permite reutilizar a porta após reinicializações
    int opcao = 1;

    setsockopt(
        socketServidor,
        SOL_SOCKET,
        SO_REUSEADDR,
        &opcao,
        sizeof(opcao)
    );

    memset(&enderecoServidor, 0, sizeof(enderecoServidor));

    enderecoServidor.sin_family = AF_INET;
    enderecoServidor.sin_port = htons(TCP_SERVER_PORT);
    enderecoServidor.sin_addr.s_addr = htonl(INADDR_ANY);

    // Vincula a porta
    if (bind(
        socketServidor,
        (struct sockaddr *)&enderecoServidor,
        sizeof(enderecoServidor)
    ) < 0)
    {
        ESP_LOGE(TAG_TCP, "Erro no bind: errno=%d", errno);
        close(socketServidor);
        vTaskDelete(NULL);
        return;
    }

    // Começa a escutar conexões
    if (listen(socketServidor, TCP_MAX_CLIENTS) < 0)
    {
        ESP_LOGE(TAG_TCP, "Erro no listen: errno=%d", errno);
        close(socketServidor);
        vTaskDelete(NULL);
        return;
    }

    ESP_LOGI(TAG_TCP, "Servidor TCP iniciado na porta %d", TCP_SERVER_PORT);

    while (1)
    {
        struct sockaddr_in enderecoCliente;
        socklen_t tamanhoEndereco = sizeof(enderecoCliente);

        int socketCliente = accept(
            socketServidor,
            (struct sockaddr *)&enderecoCliente,
            &tamanhoEndereco
        );

        if (socketCliente < 0)
        {
            ESP_LOGE(TAG_TCP, "Erro no accept: errno=%d", errno);
            continue;
        }

        // Procura uma vaga disponível
        int indice = -1;

        for (int i = 0; i < TCP_MAX_CLIENTS; i++)
        {
            if (clientesTCP[i].socket == -1)
            {
                indice = i;
                break;
            }
        }

        // Limite de clientes atingido
        if (indice == -1)
        {
            ESP_LOGW(TAG_TCP, "Limite de clientes atingido");

            close(socketCliente);
            continue;
        }

        tcpCliente_t *cliente = &clientesTCP[indice];

        cliente->socket = socketCliente;

        inet_ntop(
            AF_INET,
            &enderecoCliente.sin_addr,
            cliente->ip,
            sizeof(cliente->ip)
        );

        ESP_LOGI(
            TAG_TCP,
            "Nova conexao: %s (vaga %d)",
            cliente->ip,
            indice
        );

        // Cria tarefa para atender o cliente
        BaseType_t resultado = xTaskCreate(
            taskClienteTCP,
            "tcp_cliente",
            3072,
            cliente,
            5,
            NULL
        );

        if (resultado != pdPASS)
        {
            ESP_LOGE(TAG_TCP, "Erro ao criar tarefa do cliente");

            close(socketCliente);
            cliente->socket = -1;
        }
    }
}

/*=====================================================
Inicialização do servidor
=====================================================*/
esp_err_t iniciaServidorTCP(void)
{
    BaseType_t resultado = xTaskCreate(
        taskServidorTCP,
        "tcp_server",
        4096,
        NULL,
        5,
        NULL
    );

    if (resultado != pdPASS)
    {
        ESP_LOGE(TAG_TCP, "Erro ao criar tarefa do servidor");
        return ESP_FAIL;
    }

    return ESP_OK;
}