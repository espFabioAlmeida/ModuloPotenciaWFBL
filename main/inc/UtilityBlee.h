#ifndef UTILITY_BLEE_H
#define UTILITY_BLEE_H

void enviaRespostaBLE(const char *mensagem);

esp_err_t salvaDeviceNameSenhaBLE(char *nome, uint32_t senha);

esp_err_t carregaDeviceNameSenhaBLE(char *nome, uint32_t senha);

#endif