#include "inc/global.h"
#include "inc/UtilityGPIO.h"

void tarefas10ms() {
    static uint16_t contadorTempoFrequenciaMotor = 0;
    static uint16_t contadorMotor = 0;
    static bool whileIn1 = false;

    if(readPin(IN1)) {
        whileIn1 = false;
    }
    else {
        if(!whileIn1) {
            contadorMotor ++;
        }       
        whileIn1 = true;
    }
    setPin(LED_IN, whileIn1);

    contadorTempoFrequenciaMotor ++;
    if(contadorTempoFrequenciaMotor >= 100) { // 100 * 10ms = 1s
        contadorTempoFrequenciaMotor = 0;
        frequenciaMotorLocal = contadorMotor * 100;
        contadorMotor = 0;
    }
}

void tarefas100ms() {
    static bool flagLedCPU = false;
    flagLedCPU = !flagLedCPU;
    setPin(LED_CPU, flagLedCPU);

    if(flagLedCOM) {
        off(LED_COM);
        flagLedCOM = false;
    }
    else {
        on(LED_COM);
    }

    flagAtualizaMotor = true;

    for(uint16_t i = 0; i < 4; i++) {
        if(contadorTimeoutAP[i] < TIMEOUT_AP) {
            contadorTimeoutAP[i] ++;
        }
    }
    
    if(contadorTimeoutSTA < TIMEOUT_STA) {
        contadorTimeoutSTA ++;  
    }
}

void tarefas1s() {

}