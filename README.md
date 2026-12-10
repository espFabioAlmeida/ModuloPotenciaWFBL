# ModuloPotenciaWFBL
Projeto Automasensor: ModuloPotenciaWFBL

# Escopo
Possui as mesmas funções dos demais módulo de potência, porém recebendo os comandos por WiFi e configurações por Bluetooth <br>
Aciona a PWM conforme o comando recebido pela wifi <br>
Conecta em uma rede WiFi com o nome e a senha recebidos por bluetooth <br>
O ip é fixo, e é recebido por bluetooth <br>
O equipamento cria um server para receber os comandos por telnet, na porta 23. <br> 
Após 62s sem receber uma atualização o módulo desliga a saída por segurança. <br>

# Protocolo Telnet
Servidor na Porta 23. Criado apenas no AP <br>
Limite de 10 sockets <br>
Comando APP para access point: $,01,CARGA_MOTOR1,CARGA_MOTOR2,CARGA_MOTOR3,CARGA_MOTOR4,\r\n <br>
Enviar a carga (pwm) de cada um dos motores, entre 0(desligado) e 4095(100%). <br>
Resposta do AP: $,01,FREQUENCIA_MOTOR1,FREQUENCIA_MOTOR2,FREQUENCIA_MOTOR3,FREQUENCIA_MOTOR4,\r\n <br>
Responde com a frequencia de entrada de cada um dos motores. NÃO REALIZA CONTROLE. <br>
O ip do accesspoint deverá sempre ser terminado em 1. <br>
<br>
Comando entre estações e access point: $,02,NUMERO_MOTOR,FREQUENCIA,\r\n <br>
NUMERO_MOTOR: Valor entre 1 e 4, conformo configurado no BLE. <br>
Resposta do AP: $,02,CARGA_PWM,\r\n <br>
Repasse da CARGA_PWM. <br>

# Protocolo Bluetooth
Deve ser configurado o MTU para 500 bytes. <br>
Os dados enviados deverão ser do tipo "command". <br>
<br>
Comando 1: $,01,MODO_WIFI,\r\n <br>
MODO_WIFI: 1=MODO_ESTACAO, 2=MODO_AP <br>
<br>
Resposta: Responde o mesmo <br>
<br>
Comando 2: $,02,WIFI_SSID,WIFI_PASS,\r\n <br>
Mesmo comando para estação e access point. <br>
WIFI_SSID: nome do ssid, máximo de 64 caracteres (proibido ',' e '$') <br>
WIFI_PASS: senha, máximo de 64 caracteres (proibido ',' e '$') <br>
<br>
Resposta: Responde o mesmo <br>
<br>
Comando 3: $,03,NUMERO_MOTOR,\r\n <br>
NUMERO_MOTOR: NÚMERO DO MOTOR 1~4 <br>
<br>
Resposta: Responde o mesmo <br>
<br>
Comando 4: $,04,\r\n <br>
Ler ip, gateway e mask
<br>
Resposta: $,04,IP,GATEWAY,MASK,DNS,\r\n <br>
Apesar de enviar o DNS, normalmente vem vazio. <br>
<br>
Comando 5: $,05,IP,GATEWAY,MASK,DNS,\r\n <br>
Fixar IP, somente no modo Estação. <br>
DNS normalmente não surte efeito. <br>
<br>
Resposta: $,05,OK,\r\n <br>
Responde somente OK, pois elva alguns segundos para trocar o ip, usar o comando 4 para ler. <br>
<br>
Comando 6: $,06,\r\n <br>
Habilita o dhcp client. <br>
<br>
Resposta: $,06,OK,\r\n <br>
Responde somente OK, pois elva alguns segundos para trocar o ip, usar o comando 4 para ler. <br>
<br>
Comando 7: $,07,\r\n <br>
Lê o modo de operação wifi. <br>
<br>
Resposta: $,07,MODO_WIFI,\r\n <br>
MODO_WIFI: 1=MODO_ESTACAO, 2=MODO_AP <br>
<br>
Comando 8: $,08,\r\n <br>
Lê o SSID configurado, serve tanto para estação quanto para access point. <br>
<br>
Resposta: $,08,SSID,\r\n <br>
<br>
Comando 9: $,09,\r\n <br>
Lê o status da rede. <br>
<br>
Resposta: $,09,STATUS,\r\n <br>
STATUS: CONNECTED ou DISCONNECTED <br>
<br>
Comando 10: $,10,IP,\r\n <br>
Configura o IP no modo access point. <br>
O gateway é fixado com o mesmo endereço do IP enviado. <br>
MASK fica sempre sendo 255.255.255.0 <br>
O servidor DHCP é sempre acionado por padrão, não dá para desativar. <br>
<br>
Resposta: $,10,OK,\r\n <br>
Responde somente OK, pois elva alguns segundos para trocar o ip, usar o comando 4 para ler. <br>
<br>

# Protocolo USB
Utilizado como debugger. <br>
Configura BLE: $BLE,BLE_NAME,BLE_SENHA\r\n
BLE_NAME: Configura o nome BLE. Máximo de 32 caracteres. <br>
BLE_SENHA: Somente números, e deve ter sempre 6 dígitos (não começar com zero). <br>
Após enviar o comando e receber o OK, necessário reinicar a placa para surtir efeito. <br>

# Build-Prod
https://docs.espressif.com/projects/esp-test-tools/en/latest/esp32/production_stage/tools/flash_download_tool.html <br>
Executar em "Open ESP-IDF Terminal" <br>
Comando build: <br>
idf.py build <br>
Comando merge <br>
idf.py merge-bin <br>
Local: build/default/merged-binary.bin <br>
<br>
Caso dê erro: <br>
CMakePresets.json <br>
Trocar: "binaryDir": "${sourceDir}/build/default" <br>
Por:  "binaryDir": "build/default" <br>