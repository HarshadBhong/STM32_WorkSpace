/*
 * DHT11.c
 *
 *  Created on: Jul 3, 2026
 *      Author: Harshad Bhong
 */

#include "DHT11.h"

/*********************************************************************
 *                      EXTERNAL HANDLES
 *********************************************************************/
extern TIM_HandleTypeDef htim2;

/*********************************************************************
 *                      PRIVATE FUNCTIONS
 *********************************************************************/
static void DHT11_SetPinOutput(void);
static void DHT11_SetPinInput(void);
static HAL_StatusTypeDef DHT11_Start(void);
static uint8_t DHT11_ReadBit(void);
static uint8_t DHT11_ReadByte(void);
/*********************************************************************
 *                      MICROSECOND DELAY
 *********************************************************************/
void DHT11_DelayUs(uint16_t us)
{
    __HAL_TIM_SET_COUNTER(&htim2, 0);

    while(__HAL_TIM_GET_COUNTER(&htim2) < us);
}

/*********************************************************************
 *                      GPIO OUTPUT
 *********************************************************************/
static void DHT11_SetPinOutput(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    GPIO_InitStruct.Pin = DHT11_PIN;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;

    HAL_GPIO_Init(DHT11_PORT, &GPIO_InitStruct);
}

//static void DHT11_SetPinOutput(void)
//{
//    /* PB0 -> Output Push Pull */
//
//    GPIOB->CRL &= ~(0x0F << (0 * 4));   // Clear CNF0 and MODE0
//    GPIOB->CRL |=  (0x03 << (0 * 4));   // MODE=11 (50MHz), CNF=00 (Push-Pull)
//}


/*********************************************************************
 *                      GPIO INPUT
 *********************************************************************/
static void DHT11_SetPinInput(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    GPIO_InitStruct.Pin = DHT11_PIN;
//    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
//    GPIO_InitStruct.Pull = GPIO_PULLUP;
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_NOPULL;


    HAL_GPIO_Init(DHT11_PORT, &GPIO_InitStruct);
}


//static void DHT11_SetPinInput(void)
//{
//    /* PB0 -> Floating Input */
//
//    GPIOB->CRL &= ~(0x0F << (0 * 4));   // Clear CNF0 and MODE0
//    GPIOB->CRL |=  (0x04 << (0 * 4));   // MODE=00, CNF=01 (Floating input)
//}
/*********************************************************************
 *                  DHT11 START HANDSHAKE
 *********************************************************************/
static HAL_StatusTypeDef DHT11_Start(void)
{
    uint32_t timeout;

    /* MCU drives line as output */
    DHT11_SetPinOutput();

    /* Pull LOW for at least 18 ms */
    HAL_GPIO_WritePin(DHT11_PORT, DHT11_PIN, GPIO_PIN_RESET);
    HAL_Delay(20);

    HAL_GPIO_WritePin(DHT11_PORT, DHT11_PIN, GPIO_PIN_SET);

    DHT11_SetPinInput();

    DHT11_DelayUs(40);

    /* Sensor should pull LOW within ~80 us */

    timeout = __HAL_TIM_GET_COUNTER(&htim2);

    while(HAL_GPIO_ReadPin(DHT11_PORT, DHT11_PIN))
    {
        if((uint16_t)(__HAL_TIM_GET_COUNTER(&htim2)-timeout) > 150)
        {
            return 1;
        }
    }

    /* Sensor keeps LOW about 80 us */

    timeout = __HAL_TIM_GET_COUNTER(&htim2);

    while(!HAL_GPIO_ReadPin(DHT11_PORT, DHT11_PIN))
    {
        if((uint16_t)(__HAL_TIM_GET_COUNTER(&htim2)-timeout) > 150)
        {
            return 2;
        }
    }

    /* Sensor keeps HIGH about 80 us */

    timeout = __HAL_TIM_GET_COUNTER(&htim2);

    while(HAL_GPIO_ReadPin(DHT11_PORT, DHT11_PIN))
    {
        if((uint16_t)(__HAL_TIM_GET_COUNTER(&htim2)-timeout) > 150)
        {
            return 3;
        }
    }

    return HAL_OK;
}

/*********************************************************************
 *                      READ SINGLE BIT
 *********************************************************************/
static uint8_t DHT11_ReadBit(void)
{
    uint32_t timeout;

    /* Wait until line becomes HIGH */

    timeout = __HAL_TIM_GET_COUNTER(&htim2);

    while(!HAL_GPIO_ReadPin(DHT11_PORT,DHT11_PIN))
    {
        if((uint16_t)(__HAL_TIM_GET_COUNTER(&htim2)-timeout) > 120)
        {
            return 0;
        }
    }

    /* HIGH pulse started */

    __HAL_TIM_SET_COUNTER(&htim2,0);

    /* Wait until HIGH pulse ends */

    while(HAL_GPIO_ReadPin(DHT11_PORT,DHT11_PIN))
    {
        if(__HAL_TIM_GET_COUNTER(&htim2) > 90)
        {
            break;
        }
    }

    /* HIGH pulse width determines bit */

    if(__HAL_TIM_GET_COUNTER(&htim2) > 35)
    {
        return 1;
    }

    return 0;
}

/*********************************************************************
 *                      READ ONE BYTE
 *********************************************************************/
static uint8_t DHT11_ReadByte(void)
{
    uint8_t i;
    uint8_t value = 0;

    for(i=0;i<8;i++)
    {
        value <<= 1;

        value |= DHT11_ReadBit();
    }

    return value;
}

/*********************************************************************
 *                      READ COMPLETE DHT11 DATA
 *********************************************************************/
HAL_StatusTypeDef DHT11_Read(DHT11_Data_t *data)
{
    uint8_t HumInt;
    uint8_t HumDec;
    uint8_t TempInt;
    uint8_t TempDec;
    uint8_t Checksum;

    /* Check pointer */
    if(data == NULL)
    {
        return HAL_ERROR;
    }

    /* Start communication */
//    if(DHT11_Start() != HAL_OK)
//    {
//        return HAL_ERROR;
//    }

    HAL_StatusTypeDef status;

    status = DHT11_Start();

    if(status != HAL_OK)
    {
        return status;
    }

    /* Read 5 bytes */
    HumInt   = DHT11_ReadByte();
    HumDec   = DHT11_ReadByte();
    TempInt  = DHT11_ReadByte();
    TempDec  = DHT11_ReadByte();
    Checksum = DHT11_ReadByte();

    /* Verify checksum */
    if(Checksum != (uint8_t)(HumInt + HumDec + TempInt + TempDec))
    {
        return HAL_ERROR;
    }

    /* Store data */
    data->Humidity_Int     = HumInt;
    data->Humidity_Dec     = HumDec;
    data->Temperature_Int  = TempInt;
    data->Temperature_Dec  = TempDec;

    return HAL_OK;
}
