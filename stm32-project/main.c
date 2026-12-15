#include "stm32h5xx_hal.h"
#include "aes_config.h"
#include <string.h>
#include <stdio.h>

static CRYP_HandleTypeDef hcryp;
static UART_HandleTypeDef huart3;

static void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_USART3_UART_Init(void);
static void MX_CRYP_Init(void);

static void print(const char *s)
{
    HAL_UART_Transmit(&huart3, (uint8_t *)s, strlen(s), HAL_MAX_DELAY);
}

static void print_hex(const uint8_t *data, uint32_t len)
{
    char ch[4];
    for (uint32_t i = 0; i < len; i++) {
        int n = snprintf(ch, sizeof(ch), "%02X ", data[i]);
        HAL_UART_Transmit(&huart3, (uint8_t *)ch, n, HAL_MAX_DELAY);
        if ((i % 16) == 15) print("\r\n");
    }
    print("\r\n");
}

int main(void)
{
    HAL_Init();
    SystemClock_Config();
    MX_GPIO_Init();
    MX_USART3_UART_Init();
    MX_CRYP_Init();

    static uint8_t plaintext[CIPHERTEXT_LEN];

    print("\r\n=== STM32H533 AES-256-CBC Entschluesselung ===\r\n");
    print("Ciphertext (Hex):\r\n");
    print_hex(CIPHERTEXT, CIPHERTEXT_LEN);

    if (HAL_CRYP_SetKey(&hcryp, (uint8_t *)AES_KEY, CRYP_KEYSIZE_256B) != HAL_OK) {
        print("FEHLER: SetKey\r\n");
        Error_Handler();
    }
    if (HAL_CRYP_SetIV(&hcryp, (uint8_t *)AES_IV, CRYP_DATATYPE_8B) != HAL_OK) {
        print("FEHLER: SetIV\r\n");
        Error_Handler();
    }

    HAL_StatusTypeDef st = HAL_CRYP_Decrypt(&hcryp,
                                            (uint8_t *)CIPHERTEXT,
                                            CIPHERTEXT_LEN,
                                            plaintext,
                                            1000);

    if (st != HAL_OK) {
        print("FEHLER: HAL_CRYP_Decrypt fehlgeschlagen\r\n");
        Error_Handler();
    }

    uint8_t pad = plaintext[CIPHERTEXT_LEN - 1];
    uint32_t plain_len = CIPHERTEXT_LEN - pad;

    print("Entschluesselt (Hex):\r\n");
    print_hex(plaintext, CIPHERTEXT_LEN);
    print("Entschluesselt (Text):\r\n");
    HAL_UART_Transmit(&huart3, plaintext, plain_len, HAL_MAX_DELAY);
    print("\r\nFertig. PKCS#7 Padding entfernt.\r\n");

    while (1) {
        HAL_Delay(1000);
    }
}

static void MX_CRYP_Init(void)
{
    __HAL_RCC_CRYP_CLK_ENABLE();

    hcryp.Instance = CRYP;
    hcryp.Init.DataType      = CRYP_DATATYPE_8B;
    hcryp.Init.KeySize       = CRYP_KEYSIZE_256B;
    hcryp.Init.OperatingMode = CRYP_ALGO_AES_CBC;
    hcryp.Init.ChainingMode  = CRYP_CHAINMODE_AES_CBC;
    hcryp.Init.KeyWrite      = CRYP_KEY_WRITE_ENABLE;
    hcryp.Init.KeyIVConfigSkip = CRYP_KEYIVCFG_ALWAYS;

    if (HAL_CRYP_Init(&hcryp) != HAL_OK) {
        Error_Handler();
    }
}

static void MX_USART3_UART_Init(void)
{
    __HAL_RCC_USART3_CLK_ENABLE();
    __HAL_RCC_GPIOD_CLK_ENABLE();

    GPIO_InitTypeDef gpio = {0};
    gpio.Pin = GPIO_PIN_8 | GPIO_PIN_9;
    gpio.Mode = GPIO_MODE_AF_PP;
    gpio.Pull = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_LOW;
    gpio.Alternate = GPIO_AF7_USART3;
    HAL_GPIO_Init(GPIOD, &gpio);

    huart3.Instance = USART3;
    huart3.Init.BaudRate = 115200;
    huart3.Init.WordLength = UART_WORDLENGTH_8B;
    huart3.Init.StopBits = UART_STOPBITS_1;
    huart3.Init.Parity = UART_PARITY_NONE;
    huart3.Init.Mode = UART_MODE_TX_RX;
    huart3.Init.HwFlowCtl = UART_HWCONTROL_NONE;
    huart3.Init.OverSampling = UART_OVERSAMPLING_16;
    if (HAL_UART_Init(&huart3) != HAL_OK) {
        Error_Handler();
    }
}

static void MX_GPIO_Init(void)
{
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOC_CLK_ENABLE();
}

static void SystemClock_Config(void)
{
    /* Default: HSI 64 MHz – fuer Demo ausreichend.
       In CubeMX auf gewuenschten Takt (z.B. 250 MHz) umstellen. */
    RCC_OscInitTypeDef osc = {0};
    osc.OscillatorType = RCC_OSCILLATORTYPE_HSI;
    osc.HSIState = RCC_HSI_ON;
    osc.HSIDiv = RCC_HSI_DIV1;
    osc.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
    osc.PLL.PLLState = RCC_PLL_NONE;
    if (HAL_RCC_OscConfig(&osc) != HAL_OK) Error_Handler();

    RCC_ClkInitTypeDef clk = {0};
    clk.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK |
                    RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
    clk.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
    clk.AHBCLKDivider = RCC_SYSCLK_DIV1;
    clk.APB1CLKDivider = RCC_HCLK_DIV1;
    clk.APB2CLKDivider = RCC_HCLK_DIV1;
    if (HAL_RCC_ClockConfig(&clk, FLASH_LATENCY_1) != HAL_OK) Error_Handler();
}

void Error_Handler(void)
{
    __disable_irq();
    while (1) {}
}
