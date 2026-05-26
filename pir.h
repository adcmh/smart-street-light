#ifndef __PIR_H
#define __PIR_H

#include "sys.h"

/* PA6 = PIR sensor input */
#define PIR_PORT   GPIOA
#define PIR_PIN    GPIO_Pin_6
#define PIR_READ() GPIO_ReadInputDataBit(PIR_PORT, PIR_PIN)

void PIR_Init(void);

#endif
