#ifndef JOYSTICK_H
#define JOYSTICK_H

#include <stdint.h>

typedef struct joystick
{
    /* data */
    uint16_t throttle;
    uint16_t yaw;
    uint16_t pitch;
    uint16_t roll;

    uint8_t sw1;       //arm
    uint8_t sw2;       //Mode
} __attribute__((packed)) Joystick_Data_t;

void Joystick_Init(void);
void Joystick_Read(Joystick_Data_t *data);


#endif