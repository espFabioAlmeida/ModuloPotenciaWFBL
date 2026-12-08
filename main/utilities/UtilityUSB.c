#include <stdio.h>
#include <string.h>

#include "esp_log.h"
#include "esp_system.h"


#include "inc/UtilityUSB.h"
void usbEnviaMensagem(const char *mensagem)
{
    printf("%s\r\n", mensagem);
    fflush(stdout);
}

void processaMensagemUSB(char *mensagem)
{
    ESP_LOGI(TAG_USB, "Mensagem recebida: %s", mensagem);

    // Verifica identificador do comando
    if (indexOf(mensagem, "$BLE,") < 0) {
        usbEnviaMensagem("ERROR,COMANDO_INVALIDO");
        return;
    }

    char *nome = mensagem + 5;
    char *separador = strchr(nome, ',');

    if(separador == NULL) {
        usbEnviaMensagem("ERROR,FORMATO_INVALIDO");
        return;
    }

    *separador = '\0';
    char *senha = separador + 1;

    // Valida nome
    size_t tamanhoNome = strlen(nome);
    if(tamanhoNome == 0 || tamanhoNome >= BLE_DEVICE_NAME_SIZE) {
        usbEnviaMensagem("ERROR,NOME_INVALIDO");
        return;
    }

    // Valida senha: exatamente seis dígitos
    if (strlen(senha) != 6) {
        usbEnviaMensagem("ERROR,SENHA_INVALIDA");
        return;
    }

    uint32_t novaSenha = 0;

    for(uint8_t i = 0; i < 6; i++) {
        if(senha[i] < '0' || senha[i] > '9') {
            usbEnviaMensagem("ERROR,SENHA_INVALIDA");
            return;
        }
        novaSenha = novaSenha * 10 + (senha[i] - '0');
    }

    //Verifica se existe algum caractere extra
    if (strchr(senha, ',') != NULL)
    {
        usbEnviaMensagem("ERROR,FORMATO_INVALIDO");
        return;
    }

    esp_err_t ret = salvaDeviceNameSenhaBLE(nome, novaSenha);
    if(ret != ESP_OK) {
        usbEnviaMensagem("ERROR,ERRO_AO_SALVAR_CONFIGURACAO");
        return;
    }

    usbEnviaMensagem("OK");
}