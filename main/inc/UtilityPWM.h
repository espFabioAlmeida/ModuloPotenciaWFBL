#ifndef UTILITY_PWM_H
#define UTILITY_PWM_H

#define PASSO_RAMPA 137 //3s

void pwmInit();
void updatePWM(uint16_t valor);
void salvaNumeroMotor();
void carregaNumeroMotor();

#endif