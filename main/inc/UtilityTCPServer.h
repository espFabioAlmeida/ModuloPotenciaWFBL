#ifndef UTILITY_TCPSERVER_H
#define UTILITY_TCPSERVER_H

#include "esp_err.h"

#define TCP_SERVER_PORT 23
#define TCP_MAX_CLIENTS 5

esp_err_t iniciaServidorTCP(void);

#endif