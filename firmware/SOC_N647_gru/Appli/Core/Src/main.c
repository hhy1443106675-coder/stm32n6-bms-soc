/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : STM32N6 SOC Estimator - 20-Point Batch Test (GRU Model)
  * @version        : Batch_Test_v1.0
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
// 测试用例结构体
typedef struct {
    float v;
    float i;
    float t;
    float v_avg;
    float i_int;
    float target_soc;
} TestCase;
/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
// ========================================================
// 1. 归一化参数 (基于 soc_data.csv 精确计算)
// ========================================================
#define V_MEAN      0.710820f
#define V_SCALE     0.252053f
#define I_MEAN      0.752365f
#define I_SCALE     0.079167f
#define T_MEAN      0.672249f
#define T_SCALE     0.332353f
#define V_AVG_MEAN  0.710730f
#define V_AVG_SCALE 0.248663f
#define I_INT_MEAN  1.960570f
#define I_INT_SCALE 0.953496f

// GRU 模型的时间窗口 (30步)
#define TIME_STEPS  30
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */
/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
extern UART_HandleTypeDef huart1;

// --- AI 核心变量 ---
ai_handle network = AI_HANDLE_NULL;

// 激活内存 (Activations): 64字节对齐
// GRU 模型内部状态较多，分配足够的空间
AI_ALIGNED(64) ai_u8 activations[AI_NETWORK_DATA_ACTIVATIONS_SIZE + 4096];

// 输入输出 Buffer
ai_buffer *ai_input;
ai_buffer *ai_output;

// --- 输入缓冲区 (关键扩容) ---
// GRU 需要: 30步 * 5特征 = 150 float
// 分配 256 float (1KB) 以确保对齐和越界安全
AI_ALIGNED(64) ai_float in_data_buffer[256];
AI_ALIGNED(64) ai_float out_data_buffer[64];

// --- 20组真实测试数据 (覆盖 SOC 2% ~ 98%) ---
// 数据源: soc_data.csv
TestCase test_dataset[20] = {
    { 0.3061f, 0.7510f, 0.5637f, 0.3035f, 0.5682f, 0.0628f },  // Target ~6%
    { 0.3949f, 0.8020f, 0.9212f, 0.3290f, 0.5725f, 0.0705f },  // Target ~7%
    { 0.5481f, 0.8755f, 0.9269f, 0.4425f, 0.6967f, 0.1211f },  // Target ~12%
    { 0.5936f, 0.8755f, 0.9232f, 0.5582f, 0.8568f, 0.1716f },  // Target ~17%
    { 0.1274f, 0.5828f, 0.3144f, 0.2256f, 0.6666f, 0.2221f },  // Target ~22%
    { 0.3844f, 0.5660f, 0.9377f, 0.4659f, 0.8155f, 0.2726f },  // Target ~27%
    { 0.6218f, 0.8755f, 0.9314f, 0.5919f, 1.0037f, 0.3232f },  // Target ~32%
    { 0.3282f, 0.6298f, 0.2974f, 0.3696f, 1.1214f, 0.3737f },  // Target ~37%
    { 0.6805f, 0.8755f, 0.9399f, 0.6592f, 1.3046f, 0.4242f },  // Target ~42%
    { 0.6109f, 0.8395f, 0.5496f, 0.5474f, 1.4305f, 0.4747f },  // Target ~47%
    { 0.5558f, 0.5719f, 0.9263f, 0.5936f, 1.5739f, 0.5253f },  // Target ~53%
    { 0.6123f, 0.7466f, 0.0396f, 0.5320f, 1.7304f, 0.5758f },  // Target ~58%
    { 0.8277f, 0.8755f, 0.9446f, 0.7997f, 1.8696f, 0.6263f },  // Target ~63%
    { 0.5457f, 0.6128f, 0.0340f, 0.6589f, 2.0289f, 0.6768f },  // Target ~68%
    { 0.5989f, 0.5614f, 0.2748f, 0.6674f, 2.1842f, 0.7274f },  // Target ~73%
    { 0.7683f, 0.6798f, 0.5411f, 0.7881f, 2.3349f, 0.7779f },  // Target ~78%
    { 0.9775f, 0.8382f, 0.9433f, 0.9736f, 2.5625f, 0.8284f },  // Target ~83%
    { 0.9775f, 0.8239f, 0.9405f, 0.9776f, 2.6421f, 0.8789f },  // Target ~88%
    { 0.9775f, 0.8021f, 0.9326f, 0.9775f, 2.7916f, 0.9295f },  // Target ~93%
    { 0.9775f, 0.7688f, 0.9235f, 0.9775f, 2.9403f, 0.9800f },  // Target ~98%
};
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
static void SystemIsolation_Config(void);
/* USER CODE BEGIN PFP */
void AI_Init_Process(void);
float AI_Compute_SOC(float v, float i, float t, float v_avg, float i_int);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
// 串口重定向
int _write(int file, char *ptr, int len) {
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
  // 1. 开启 I-Cache (指令缓存)
  SCB_EnableICache();

  // 2. 🔴 关闭 D-Cache (数据缓存) - 裸机模式下推荐关闭以简化 Cache 一致性管理
  // SCB_EnableDCache();
  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/
  HAL_Init();

  /* USER CODE BEGIN Init */
  /* USER CODE END Init */

  /* USER CODE BEGIN SysInit */
  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  SystemIsolation_Config(); // N6 安全配置 (必须最先调用)
  MX_GPIO_Init();
  MX_CACHEAXI_Init();
  MX_CRC_Init();
  MX_USART1_UART_Init();

  /* USER CODE BEGIN 2 */
  printf("\r\n=======================================\r\n");
  printf(" STM32N6 SOC 20-Point Batch Test\r\n");
  printf(" GRU Model (Static Fill Mode)\r\n");
  printf("=======================================\r\n");

  // 初始化 AI
  AI_Init_Process();
  printf("AI Model Loaded. Starting Loop...\r\n\r\n");
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  int i = 0;
  float total_abs_error = 0.0f;

  while (1)
  {
    /* USER CODE BEGIN 3 */

    // 1. 获取当前测试用例
    TestCase tc = test_dataset[i];

    // 2. 执行 AI 推理
    // 注意：AI_Compute_SOC 内部会自动将这一个点的数据复制 30 份填满时间窗口
    float predicted_soc = AI_Compute_SOC(tc.v, tc.i, tc.t, tc.v_avg, tc.i_int);

    // 3. 计算误差
    float error_percent = (predicted_soc - tc.target_soc) * 100.0f;
    float abs_error = (error_percent > 0) ? error_percent : -error_percent;
    total_abs_error += abs_error;

    // 4. 打印单行结果
    // 格式：[序号] 目标值 | 预测值 | 误差% | 输入电压
    printf("[%02d] Targ:%.4f | Pred:%.4f | Err:%+.2f%% | V:%.2f\r\n",
           i+1, tc.target_soc, predicted_soc, error_percent, tc.v);

    // 5. LED 指示：误差 < 5% 亮灯，> 5% 灭灯 (假设 PG10 是 LED)
    if (abs_error < 5.0f) {
        HAL_GPIO_WritePin(GPIOG, GPIO_PIN_10, GPIO_PIN_SET);
    } else {
        HAL_GPIO_WritePin(GPIOG, GPIO_PIN_10, GPIO_PIN_RESET);
    }

    // 6. 延时与循环控制
    HAL_Delay(200); // 200ms 测一个点，快速刷屏

    i++;
    if (i >= 20) {
        // 跑完一轮 20 个点，打印统计信息
        printf("---------------------------------------\r\n");
        printf(" Batch Complete. Avg Error: %.2f%%\r\n", total_abs_error / 20.0f);
        printf("---------------------------------------\r\n\r\n");

        i = 0;
        total_abs_error = 0.0f;
        HAL_Delay(3000); // 停顿 3 秒方便查看
    }
  }
  /* USER CODE END 3 */
}

/**
  * @brief RIF (Resource Isolation Framework) Initialization
  */
static void SystemIsolation_Config(void)
{
  __HAL_RCC_RIFSC_CLK_ENABLE();

  // 赋予 非特权级(NPRIV) 安全(SEC) 访问权限
  HAL_GPIO_ConfigPinAttributes(GPIOE, GPIO_PIN_10, GPIO_PIN_SEC|GPIO_PIN_NPRIV);
  HAL_GPIO_ConfigPinAttributes(GPIOG, GPIO_PIN_10, GPIO_PIN_SEC|GPIO_PIN_NPRIV); // LED
  HAL_GPIO_ConfigPinAttributes(GPIOA, GPIO_PIN_9,  GPIO_PIN_SEC|GPIO_PIN_NPRIV); // UART TX
  HAL_GPIO_ConfigPinAttributes(GPIOA, GPIO_PIN_10, GPIO_PIN_SEC|GPIO_PIN_NPRIV); // UART RX
}

/* USER CODE BEGIN 4 */

// --- AI 初始化函数 ---
void AI_Init_Process(void) {
    ai_error err;

    // 1. 创建网络
    err = ai_network_create(&network, AI_NETWORK_DATA_CONFIG);
    if (err.type != AI_ERROR_NONE) {
        printf("AI Create Error: %d.%d\r\n", err.type, err.code);
        while(1);
    }

    // 2. 绑定参数
    ai_network_params params = AI_NETWORK_PARAMS_INIT(
        AI_NETWORK_DATA_WEIGHTS(ai_network_data_weights_get()),
        AI_NETWORK_DATA_ACTIVATIONS(activations)
    );

    // 3. 初始化
    if (!ai_network_init(network, &params)) {
        printf("AI Init Error!\r\n");
        while(1);
    }

    // 4. 获取句柄
    ai_input = ai_network_inputs_get(network, NULL);
    ai_output = ai_network_outputs_get(network, NULL);
}

// --- AI 计算函数 (适配 GRU 静态测试) ---
float AI_Compute_SOC(float v, float i, float t, float v_avg, float i_int) {

    // 1. 归一化 (Standard Scaler)
    float n_v     = (v - V_MEAN) / V_SCALE;
    float n_i     = (i - I_MEAN) / I_SCALE;
    float n_t     = (t - T_MEAN) / T_SCALE;
    float n_v_avg = (v_avg - V_AVG_MEAN) / V_AVG_SCALE;
    float n_i_int = (i_int - I_INT_MEAN) / I_INT_SCALE;

    // 2. 【核心逻辑】数据填充
    // 将当前这一个测试点的特征，复制 30 次，填满 GRU 的时间窗口
    for (int step = 0; step < TIME_STEPS; step++) {
        int base_idx = step * 5;

        in_data_buffer[base_idx + 0] = n_v;
        in_data_buffer[base_idx + 1] = n_i;
        in_data_buffer[base_idx + 2] = n_t;
        in_data_buffer[base_idx + 3] = n_v_avg;
        in_data_buffer[base_idx + 4] = n_i_int;
    }

    // 3. 绑定 Buffer 指针
    ai_input[0].data = AI_HANDLE_PTR(in_data_buffer);
    ai_output[0].data = AI_HANDLE_PTR(out_data_buffer);

    // 4. 运行推理
    ai_i32 run_res = ai_network_run(network, ai_input, ai_output);

    if (run_res != 1) {
        ai_error err = ai_network_get_error(network);
        printf("AI Run Error: %d.%d\r\n", err.type, err.code);
        return -1.0f;
    }

    // 5. 返回 SOC
    return out_data_buffer[0];
}

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  __disable_irq();
  while (1) {}
}

#ifdef USE_FULL_ASSERT
void assert_failed(uint8_t *file, uint32_t line) {}
#endif
