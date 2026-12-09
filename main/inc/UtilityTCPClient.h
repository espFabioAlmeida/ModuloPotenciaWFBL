#ifndef UTILITY_TCP_CLIENT_H
#define UTILITY_TCP_CLIENT_H

#include "esp_err.h"

#define TCP_CLIENT_PORT 23
#define TCP_INTERVALO_REQUISICAO_MS 1000

esp_err_t iniciaClienteTCP(void);

#endif