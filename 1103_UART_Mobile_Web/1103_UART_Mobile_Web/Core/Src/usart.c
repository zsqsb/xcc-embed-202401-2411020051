/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    usart.c
  * @brief   This file provides code for the configuration
  *          of the USART instances.
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "usart.h"

/* USER CODE BEGIN 0 */
#define UART_RX_BUFFER_SIZE 512U
#define UART_RX_BUFFER_MASK (UART_RX_BUFFER_SIZE - 1U)

static uint8_t uart1_rx_byte;
static uint8_t uart1_rx_buffer[UART_RX_BUFFER_SIZE];
static volatile uint16_t uart1_rx_head;
static volatile uint16_t uart1_rx_tail;
/* USER CODE END 0 */

UART_HandleTypeDef huart1;

/* USART1 init function */

void MX_USART1_UART_Init(void)
{

  /* USER CODE BEGIN USART1_Init 0 */

  /* USER CODE END USART1_Init 0 */

  /* USER CODE BEGIN USART1_Init 1 */

  /* USER CODE END USART1_Init 1 */
  huart1.Instance = USART1;
  huart1.Init.BaudRate = 115200;
  huart1.Init.WordLength = UART_WORDLENGTH_8B;
  huart1.Init.StopBits = UART_STOPBITS_1;
  huart1.Init.Parity = UART_PARITY_NONE;
  huart1.Init.Mode = UART_MODE_TX_RX;
  huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart1.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART1_Init 2 */

  /* USER CODE END USART1_Init 2 */

}

void HAL_UART_MspInit(UART_HandleTypeDef* uartHandle)
{

  GPIO_InitTypeDef GPIO_InitStruct = {0};
  if(uartHandle->Instance==USART1)
  {
  /* USER CODE BEGIN USART1_MspInit 0 */

  /* USER CODE END USART1_MspInit 0 */
    /* USART1 clock enable */
    __HAL_RCC_USART1_CLK_ENABLE();

    __HAL_RCC_GPIOA_CLK_ENABLE();
    /**USART1 GPIO Configuration
    PA9     ------> USART1_TX
    PA10     ------> USART1_RX
    */
    GPIO_InitStruct.Pin = GPIO_PIN_9|GPIO_PIN_10;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    GPIO_InitStruct.Alternate = GPIO_AF7_USART1;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    /* USART1 interrupt Init */
    HAL_NVIC_SetPriority(USART1_IRQn, 1, 0);
    HAL_NVIC_EnableIRQ(USART1_IRQn);
  /* USER CODE BEGIN USART1_MspInit 1 */

  /* USER CODE END USART1_MspInit 1 */
  }
}

void HAL_UART_MspDeInit(UART_HandleTypeDef* uartHandle)
{

  if(uartHandle->Instance==USART1)
  {
  /* USER CODE BEGIN USART1_MspDeInit 0 */

  /* USER CODE END USART1_MspDeInit 0 */
    /* Peripheral clock disable */
    __HAL_RCC_USART1_CLK_DISABLE();

    /**USART1 GPIO Configuration
    PA9     ------> USART1_TX
    PA10     ------> USART1_RX
    */
    HAL_GPIO_DeInit(GPIOA, GPIO_PIN_9|GPIO_PIN_10);

    /* USART1 interrupt Deinit */
    HAL_NVIC_DisableIRQ(USART1_IRQn);
  /* USER CODE BEGIN USART1_MspDeInit 1 */

  /* USER CODE END USART1_MspDeInit 1 */
  }
}

/* USER CODE BEGIN 1 */
void UART1_Echo_Start(void)
{
  uart1_rx_head = 0U;
  uart1_rx_tail = 0U;
  HAL_UART_Receive_IT(&huart1, &uart1_rx_byte, 1U);
}

/* 只读取不消费：把缓冲区里连续的一段拷到 dst，返回字节数（0 表示空） */
uint16_t UART1_PeekChunk(uint8_t *dst, uint16_t max_len)
{
  uint16_t head = uart1_rx_head;
  uint16_t tail = uart1_rx_tail;
  uint16_t count;
  uint16_t i;

  if (head == tail || max_len == 0U)
  {
    return 0U;
  }

  count = (uint16_t)((head + UART_RX_BUFFER_SIZE - tail) & UART_RX_BUFFER_MASK);
  if (count > max_len)
  {
    count = max_len;
  }
  if (count > (uint16_t)(UART_RX_BUFFER_SIZE - tail))
  {
    count = (uint16_t)(UART_RX_BUFFER_SIZE - tail);
  }

  for (i = 0U; i < count; i++)
  {
    dst[i] = uart1_rx_buffer[tail + i];
  }
  return count;
}

/* 发送成功后调用：丢弃已经拷走的那一段 */
void UART1_ConsumeChunk(uint16_t len)
{
  uart1_rx_tail = (uint16_t)((uart1_rx_tail + len) & UART_RX_BUFFER_MASK);
}

void UART1_SendString(const char *text)
{
  uint16_t len = 0U;

  while (text[len] != '\0')
  {
    len++;
  }
  if (len > 0U)
  {
    HAL_UART_Transmit(&huart1, (uint8_t *)text, len, 100U);
  }
}

/* 每收到 1 字节进一次中断：存入缓冲区后重新挂起接收 */
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
  if (huart->Instance == USART1)
  {
    uint16_t next = (uint16_t)((uart1_rx_head + 1U) & UART_RX_BUFFER_MASK);
    if (next != uart1_rx_tail)
    {
      uart1_rx_buffer[uart1_rx_head] = uart1_rx_byte;
      uart1_rx_head = next;
    }
    HAL_UART_Receive_IT(&huart1, &uart1_rx_byte, 1U);
  }
}

/* 溢出等错误后清标志并重新挂起接收，避免中断停摆 */
void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
  if (huart->Instance == USART1)
  {
    __HAL_UART_CLEAR_OREFLAG(huart);
    HAL_UART_Receive_IT(&huart1, &uart1_rx_byte, 1U);
  }
}
/* USER CODE END 1 */

