#define MOTOR_PWM 4
#define IN1 9
#define LED_CPU 38
#define LED_COM 37
#define LED_IN  36

#define BUFFER_RX_SIZE 255
#define BUFFER_TX_SIZE 255
#define WIFI_SSID_SIZE 64
#define WIFI_PASS_SIZE 64

#define USB_RX_BUFFER_SIZE 128

#define BLE_DEVICE_NAME_SIZE 32

#define TAG_WIFI "WIFI_MOTOR"
#define TAG_BLE "BLE_MOTOR"
#define TAG_MOTOR "MOTOR"
#define TAG_USB "USB"
#define TAG_TCP "TCP"

#define TIMEOUT_AP 620
#define TIMEOUT_STA 620

enum NUMERO_MOTOR {
    MOTOR_NAO_CONFIGURADO,
    MOTOR_01,
    MOTOR_02,
    MOTOR_03,
    MOTOR_04
};

extern bool 
    flagLedCOM,

    flagAtualizaMotor;

extern uint8_t 
    modoOperacaoWifi,
    numeroMotor;

extern uint16_t
    frequenciaMotorLocal,
    valorMotorLocal,

    contadorTimeoutSTA;

extern char 
    bufferBleeRX[BUFFER_RX_SIZE], 
    bufferBleeTX[BUFFER_TX_SIZE],

    wifiSSID[WIFI_SSID_SIZE],
    wifiPass[WIFI_PASS_SIZE],
    bleDeviceName[BLE_DEVICE_NAME_SIZE];

extern uint32_t bleDevicePassword;

extern int16_t
    valorFrequenciaMotor[4];

extern uint16_t 
    valorMotor[4],
    contadorTimeoutAP[4];