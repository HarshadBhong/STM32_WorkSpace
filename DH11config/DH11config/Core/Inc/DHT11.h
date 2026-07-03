/*
 * DHT11.h
 *
 *  Created on: Jul 3, 2026
 *      Author: Harshad Bhong
 */


//#ifndef __DHT11_H
//#define __DHT11_H

#ifndef INC_DHT11_H_
#define INC_DHT11_H_


#ifdef __cplusplus
extern "C" {
#endif

#include "stm32f1xx_hal.h"
#include <stdint.h>

/*********************************************************************
 *                      USER CONFIGURATION
 *********************************************************************/

#define DHT11_PORT             GPIOB
#define DHT11_PIN              GPIO_PIN_0

/*********************************************************************
 *                      DHT11 DATA STRUCTURE
 *********************************************************************/

typedef struct
{
    uint8_t Humidity_Int;
    uint8_t Humidity_Dec;

    uint8_t Temperature_Int;
    uint8_t Temperature_Dec;

}DHT11_Data_t;

/*********************************************************************
 *                      PUBLIC FUNCTIONS
 *********************************************************************/

/* Timer delay */
void DHT11_DelayUs(uint16_t us);

/* Read complete DHT11 frame */
HAL_StatusTypeDef DHT11_Read(DHT11_Data_t *data);

#ifdef __cplusplus
}
#endif

#endif /* INC_DHT11_H_ */
