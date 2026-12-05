/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : SOC AI for STM32N6 (No Cache + Fixed Variables)
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "cacheaxi.h"
#include "crc.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdio.h>
#include <string.h>
#include "ai_platform.h"
#include "network.h"
#include "network_data.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
// 训练参数
#define V_MEAN      0.710566f
#define V_SCALE     0.252048f
#define I_MEAN      0.752270f
#define I_SCALE     0.079136f
#define T_MEAN      0.672120f
#define T_SCALE     0.332417f
#define V_AVG_MEAN  0.710490f
#define V_AVG_SCALE 0.248706f
#define I_INT_MEAN  1.959910f
#define I_INT_SCALE 0.953612f
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */
/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
extern UART_HandleTypeDef huart1;

/* USER CODE BEGIN PV */
// --- [关键修复] 将这些变量放在这里，让所有函数都能看见 ---
ai_handle network = AI_HANDLE_NULL;

// 激活缓存 (64字节对齐，加大空间防越界)
AI_ALIGNED(64) ai_u8 activations[AI_NETWORK_DATA_ACTIVATIONS_SIZE + 2048];

// 输入输出指针 (全局定义，解决 undeclared 错误)
ai_buffer *ai_input;
ai_buffer *ai_output;

// 内存 Buffer (64字节对齐，且足够大)
AI_ALIGNED(64) ai_float in_data_buffer[64];
AI_ALIGNED(64) ai_float out_data_buffer[64];

volatile float estimated_soc = 0.0f;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
static void SystemIsolation_Config(void);
/* USER CODE BEGIN PFP */
void AI_Init_Process(void);
float AI_Compute_SOC(float v, float i, float t, float v_avg, float i_int);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
int _write(int file, char *ptr, int len)
{
    HAL_UART_Transmit(&huart1, (uint8_t*)ptr, len, 100);
    return len;
}
/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{
  /* USER CODE BEGIN 1 */
  // 1. 开启指令缓存
  SCB_EnableICache();
  // 🔴 关键：注释掉数据缓存 D-Cache
  // 只要关了它，CPU 和 NPU 就都在物理 RAM 上跑，就不会有同步问题了
  // SCB_EnableDCache();
  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/
  SystemCoreClockUpdate();
  HAL_Init();

  /* USER CODE BEGIN Init */
  /* USER CODE END Init */

  /* USER CODE BEGIN SysInit */
  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  SystemIsolation_Config();
  MX_GPIO_Init();
  MX_CACHEAXI_Init();
  MX_CRC_Init();
  MX_USART1_UART_Init();

  /* USER CODE BEGIN 2 */

  printf("\r\n=== STM32N6 AI (NO D-CACHE MODE) ===\r\n");

  // 初始化 AI
  AI_Init_Process();
  printf("AI Init OK.\r\n");

  // 变量定义
  float raw_V, raw_I, raw_T, raw_V_avg, raw_I_int;
  int toggle_state = 0;

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE BEGIN 3 */

    // 模拟数据切换
    if (toggle_state == 0) {
        // 0.206
        raw_V = 0.385147f; raw_I = 0.751020f; raw_T = 0.303101f;
        raw_V_avg = 0.385147f; raw_I_int = 0.685488f;
        HAL_GPIO_WritePin(GPIOG, GPIO_PIN_10, GPIO_PIN_SET);
    }
    else {
        // 0.999
    	raw_V     = 0.620000f;  // 电压中等
    	        raw_I     = 0.751020f;  // 电流不变
    	        raw_T     = 0.303101f;  // 温度不变
    	        raw_V_avg = 0.620000f;
    	        raw_I_int = 1.350000f;  // 积分值适中 (低是0.68，高是2.85)
        HAL_GPIO_TogglePin(GPIOG, GPIO_PIN_10);
    }

    // 执行推理
    float result = AI_Compute_SOC(raw_V, raw_I, raw_T, raw_V_avg, raw_I_int);

    // 打印结果 (打印原始 hex 值辅助排查)
    printf("State:%d | SOC: %.4f | V: %.3f\r\n", toggle_state, result, raw_V);

    // 切换逻辑
    if (toggle_state == 1) {
        HAL_Delay(100);
        static int count = 0;
        if (++count > 20) { count = 0; toggle_state = 0; }
    } else {
        HAL_Delay(1000);
        toggle_state = 1;
    }
  }
  /* USER CODE END 3 */
}

/**
  * @brief RIF Initialization
  */
static void SystemIsolation_Config(void)
{
  __HAL_RCC_RIFSC_CLK_ENABLE();
  // 根据实际引脚调整
  HAL_GPIO_ConfigPinAttributes(GPIOE, GPIO_PIN_10, GPIO_PIN_SEC|GPIO_PIN_NPRIV);
  HAL_GPIO_ConfigPinAttributes(GPIOG, GPIO_PIN_10, GPIO_PIN_SEC|GPIO_PIN_NPRIV);
  HAL_GPIO_ConfigPinAttributes(GPIOA, GPIO_PIN_9, GPIO_PIN_SEC|GPIO_PIN_NPRIV);
  HAL_GPIO_ConfigPinAttributes(GPIOA, GPIO_PIN_10, GPIO_PIN_SEC|GPIO_PIN_NPRIV);
}

/* USER CODE BEGIN 4 */

void AI_Init_Process(void) {
    ai_error err;

    // 删除那行报错的宏，CubeMX 已经帮我们配过时钟了

    err = ai_network_create(&network, AI_NETWORK_DATA_CONFIG);
    if (err.type != AI_ERROR_NONE) {
        printf("Create Err: %d.%d\r\n", err.type, err.code);
        while(1);
    }

    ai_network_params params = AI_NETWORK_PARAMS_INIT(
        AI_NETWORK_DATA_WEIGHTS(ai_network_data_weights_get()),
        AI_NETWORK_DATA_ACTIVATIONS(activations)
    );

    if (!ai_network_init(network, &params)) {
        printf("Init Err!\r\n");
        while(1);
    }

    // 在这里给全局变量赋值，解决 main 中报错的问题
    ai_input = ai_network_inputs_get(network, NULL);
    ai_output = ai_network_outputs_get(network, NULL);
}

float AI_Compute_SOC(float v, float i, float t, float v_avg, float i_int) {

    // 归一化
    in_data_buffer[0] = (v - V_MEAN) / V_SCALE;
    in_data_buffer[1] = (i - I_MEAN) / I_SCALE;
    in_data_buffer[2] = (t - T_MEAN) / T_SCALE;
    in_data_buffer[3] = (v_avg - V_AVG_MEAN) / V_AVG_SCALE;
    in_data_buffer[4] = (i_int - I_INT_MEAN) / I_INT_SCALE;

    // 清零 padding 区域
    memset(&in_data_buffer[5], 0, sizeof(ai_float) * (64 - 5));

    // 绑定
    ai_input[0].data = AI_HANDLE_PTR(in_data_buffer);
    ai_output[0].data = AI_HANDLE_PTR(out_data_buffer);

    // 【重要】因为 D-Cache 关了，所以 SCB_Clean / Invalidate 不需要了
    // 内存直通

    ai_i32 run_res = ai_network_run(network, ai_input, ai_output);

    if (run_res != 1) {
        ai_error err = ai_network_get_error(network);
        printf("AI ERR: T%d C%d\r\n", err.type, err.code);
        return -1.0f;
    }

    return out_data_buffer[0];
}

/* USER CODE END 4 */

void Error_Handler(void) {
  __disable_irq();
  while (1) {}
}

#ifdef USE_FULL_ASSERT
void assert_failed(uint8_t *file, uint32_t line) {}
#endif
