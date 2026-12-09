#ifndef UTILITY_GPIO_H
#define UTILITY_GPIO_H

void on(uint8_t PIN);

void off(uint8_t PIN);

void setPin(uint8_t PIN, bool status);

bool readPin(uint8_t PIN);

#endif