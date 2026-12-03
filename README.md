# ModuloPotenciaWFBL
Projeto Automasensor: ModuloPotenciaWFBL
# Escopo
Possui as mesmas funções dos demais módulo de potência, porém recebendo os comandos por WiFi e configurações por Bluetooth <br>
Aciona a PWM conforme o comando recebido pela wifi <br>
Conecta em uma rede WiFi com o nome e a senha recebidos por bluetooth <br>
O ip é fixo, e é recebido por bluetooth <br>
O equipamento cria um server para receber os comandos por telnet, na porta 23. <br> 
Após 62s sem receber uma atualização o módulo desliga a saída por segurança. <br
# Protocolo Telnet
Comando único: $,CARGA_PWM,\r\n <br>
CARGA_PWM: Valor da saída entre 0 e 4095 <br>
Resposta: $,RPM,\r\n <br>
Valor da RPM lida na entrada digital <br>
# Protocolo Bluetooth
Deve ser configurado o MTU para 500 bytes. <br>
Os dados enviados deverão ser do tipo "command". <br>
<br>
Comando 1: $,01,MODO_WIFI,\r\n <br>
MODO_WIFI: 0=MODO_ESTACAO, 1=MODO_AP <br>
<br>
Resposta: Responde o mesmo <br>
<br>
Comando 2: $,02,WIFI_SSID,WIFI_PASS,\r\n <br>
WIFI_SSID: nome do ssid, máximo de 64 caracteres (proibido ',') <br>
WIFI_PASS: senha, máximo de 64 caracteres (proibido ',') <br>
<br>
Resposta: Responde o mesmo <br>
<br>
Comando 3: $,03,NUMERO_MOTOR,\r\n <br>
NUMERO_MOTOR: NÚMERO DO MOTOR 1~4 <br>
<br>
Resposta: Responde o mesmo <br>
<br>

