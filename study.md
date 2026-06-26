# STM32 时钟系统 - 代码学习文档

## 一、项目整体架构

```
┌─────────────────────────────────────────────────────────────────┐
│                        项目架构图                                │
├─────────────────────────────────────────────────────────────────┤
│                                                                 │
│    main.c (主程序)                                               │
│       │                                                         │
│       ├── 状态机控制 (g_mode: 0显示时间 / 1调整时间 / 2计时 / 3菜单)│
│       │                                                         │
│       ├── 四大功能模式                                           │
│       │    ├── mode_show_time()      - 显示当前时间              │
│       │    ├── mode_adjust_time()    - 调整时/分                 │
│       │    ├── mode_countdown()      - 倒计时功能                │
│       │    └── print_menu()          - 打印菜单                  │
│       │                                                         │
│       └── 全局变量                                               │
│            ├── g_mode              - 当前模式                    │
│            ├── g_key_pressed       - 按键按下标志                 │
│            ├── g_key_value         - 按键值                      │
│            ├── g_adjust_sel        - 调整时间选择(时/分)          │
│            └── g_countdown_sec     - 倒计时剩余秒数               │
│                                                                 │
├─────────────────────────────────────────────────────────────────┤
│                                                                 │
│    tim .c (定时器模块)                                           │
│       │                                                         │
│       ├── TIM2定时器初始化 (每10ms中断一次)                       │
│       ├── HAL_TIM_PeriodElapsedCallback() - 秒级时钟累加         │
│       └── 全局时间变量: g_hour / g_minute / g_second            │
│                                                                 │
├─────────────────────────────────────────────────────────────────┤
│                                                                 │
│    exti.c (外部中断模块)                                         │
│       │                                                         │
│       ├── 四个按键中断服务函数                                   │
│       │    ├── KEY0_INT_IRQHandler()                            │
│       │    ├── KEY1_INT_IRQHandler()                            │
│       │    ├── KEY2_INT_IRQHandler()                            │
│       │    └── WKUP_INT_IRQHandler()                            │
│       │                                                         │
│       └── HAL_GPIO_EXTI_Callback() - 根据模式分发按键事件         │
│                                                                 │
├─────────────────────────────────────────────────────────────────┤
│                                                                 │
│    usart.c (串口模块)                                            │
│       │                                                         │
│       ├── usart_init() - 串口初始化                             │
│       ├── fputc() - printf重定向到串口                           │
│       ├── HAL_UART_RxCpltCallback() - 串口接收中断回调           │
│       └── 全局接收缓冲区: g_usart_rx_buf / g_usart_rx_sta       │
│                                                                 │
├─────────────────────────────────────────────────────────────────┤
│                                                                 │
│    其他外设驱动                                                  │
│       ├── key.h/key.c     - 按键引脚定义和扫描函数               │
│       ├── beep.h/beep.c   - 蜂鸣器控制                          │
│       ├── led.h/led.c     - LED控制                             │
│       └── tim.h           - 定时器头文件(extern声明)             │
│                                                                 │
└─────────────────────────────────────────────────────────────────┘
```

---

## 二、核心模块详解

### 2.1 定时器模块 (tim .c)

**功能**：TIM2 定时器中断实现秒级时钟

**关键代码分析：**

```c
// TIM2 定时器初始化
void tim2_int_init(uint16_t psc, uint16_t arr)
{
    __HAL_RCC_TIM2_CLK_ENABLE();  // 1. 开启TIM2时钟
    
    htim2.Instance = TIM2;         // 2. 配置定时器句柄
    htim2.Init.Prescaler = psc;    //    预分频值
    htim2.Init.Period = arr;       //    自动重装载值
    
    HAL_TIM_Base_Init(&htim2);     // 3. 初始化定时器
    
    HAL_TIM_Base_Start_IT(&htim2); // 4. 开启定时器中断
    
    HAL_NVIC_SetPriority(TIM2_IRQn, 1, 3);  // 5. 设置中断优先级
    HAL_NVIC_EnableIRQ(TIM2_IRQn);          // 6. 使能中断
}
```

**计时原理：**
- 系统时钟: 168MHz
- APB1定时器时钟: 84MHz
- 参数: `tim2_int_init(8399, 99)`
- 计算: 84MHz / (8399+1) / (99+1) = 100Hz = 每10ms进一次中断
- 累计100次中断 = 1秒，秒数加1

**中断回调函数：**

```c
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    if(htim->Instance == TIM2)
    {
        tim_tick++;              // 每10ms +1
        
        if(tim_tick >= 100)      // 累计100次 = 1秒
        {
            tim_tick = 0;
            g_second++;          // 秒+1
            // 进位逻辑: 秒→分→时
            if(g_second >= 60) { g_second=0; g_minute++; ... }
        }
    }
}
```

**时间变量定义：**

| 变量名 | 类型 | 初始值 | 说明 |
|--------|------|--------|------|
| g_hour | uint8_t | 12 | 当前小时 (0-23) |
| g_minute | uint8_t | 0 | 当前分钟 (0-59) |
| g_second | uint8_t | 0 | 当前秒数 (0-59) |

**接口关系：**

```
main.c 引用 tim.h
    ↓
tim.h 声明 extern uint8_t g_hour/g_minute/g_second
    ↓
tim .c 定义实际变量
    ↓
TIM2中断修改变量值
    ↓
main.c 读取变量打印时间
```

---

### 2.2 外部中断模块 (exti.c)

**功能**：四个按键的外部中断处理，根据当前模式分发按键事件

**中断服务函数结构：**

```c
void KEY0_INT_IRQHandler(void)
{
    HAL_GPIO_EXTI_IRQHandler(KEY0_INT_GPIO_PIN);  // HAL标准处理入口
    __HAL_GPIO_EXTI_CLEAR_IT(KEY0_INT_GPIO_PIN);   // 手动清除中断标志
}
```

**按键配置：**

| 按键 | 引脚 | 触发方式 | 内部电阻 |
|------|------|----------|----------|
| KEY0 | PE4 | 下降沿 | 上拉 |
| KEY1 | PE3 | 下降沿 | 上拉 |
| KEY2 | PE2 | 下降沿 | 上拉 |
| WKUP | PA0 | 上升沿 | 下拉 |

**核心回调函数 - HAL_GPIO_EXTI_Callback：**

```c
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    delay_ms(20);  // 消抖
    
    switch(GPIO_Pin)
    {
        case KEY0_INT_GPIO_PIN:
            if(g_mode == 3)      // 菜单模式: 切换到显示时间
                g_mode = 0;
            else if(g_mode == 1) // 调整时间: 设置按键标志
            {
                g_key_value = KEY0_PRES;
                g_key_pressed = 1;
            }
            break;
        // ... 其他按键类似
    }
}
```

**按键在不同模式下的行为：**

| 按键 | 菜单模式(3) | 显示时间(0) | 调整时间(1) | 计时模式(2) |
|------|-------------|-------------|-------------|-------------|
| KEY0 | 切换到模式0 | 无 | 减时/分 | 无 |
| KEY1 | 切换到模式1 | 无 | 切换时/分 | 无 |
| KEY2 | 切换到模式2 | 无 | 加时/分 | 无 |
| WKUP | 无 | 无 | 退出返回菜单 | 退出返回菜单 |

---

### 2.3 串口模块 (usart.c)

**功能**：串口通信，包括printf重定向和接收中断

**printf重定向原理：**

```c
int fputc(int ch, FILE *f)
{
    while ((USART1->SR & 0X40) == 0);  // 等待TXE(发送寄存器空)标志
    USART1->DR = (uint8_t)ch;          // 写入数据到DR寄存器
    return ch;
}
```

**串口接收流程：**

```
串口助手发送数据
    ↓
USART1收到1字节，触发接收中断
    ↓
HAL_UART_RxCpltCallback() 回调函数
    ↓
数据存入 g_rx_buffer[0]
    ↓
判断是否为 '\r' (0x0D) → 是则标记 bit14
    ↓
判断是否为 '\n' (0x0A) → 是则标记 bit15(接收完成)
    ↓
否则存入 g_usart_rx_buf[]，长度计数+1
    ↓
重新开启接收中断 HAL_UART_Receive_IT()
```

**接收状态位定义：**

| 位 | 值 | 含义 |
|----|-----|------|
| bit15 | 0x8000 | 接收完成标志 |
| bit14 | 0x4000 | 已收到 '\r' |
| bit13~0 | 0x3FFF | 已接收的有效字节数 |

**使用示例 (main.c 中的 parse_number_from_uart)：**

```c
uint32_t parse_number_from_uart(void)
{
    if (g_usart_rx_sta & 0x8000)  // 检查接收完成标志
    {
        len = g_usart_rx_sta & 0x3fff;  // 获取数据长度
        // 解析数字...
        g_usart_rx_sta = 0;  // 清零状态，准备下一次接收
        return num;
    }
    return 0xFFFFFFFF;  // 未收到数据
}
```

---

### 2.4 主程序模块 (main.c)

**功能**：状态机控制，四大模式切换

**全局变量说明：**

| 变量名 | 类型 | 初始值 | 说明 |
|--------|------|--------|------|
| g_mode | uint8_t | 3 | 当前模式 (0/1/2/3) |
| g_key_pressed | uint8_t | 0 | 按键按下标志 (0=无, 1=有) |
| g_key_value | uint8_t | 0 | 按键值 (KEY0_PRES=1, KEY1_PRES=2, etc) |
| g_adjust_sel | uint8_t | 0 | 调整选择 (0=时, 1=分) |
| g_countdown_sec | uint32_t | 0 | 倒计时剩余秒数 |

**模式说明：**

```
模式0 - 显示时间:
    打印当前时间 → 延时1秒 → 自动返回菜单(模式3)
    
模式1 - 调整时间:
    打印操作说明 → 循环等待按键:
        KEY0: 减(时或分)
        KEY1: 切换时/分
        KEY2: 加(时或分)
        WKUP: 保存退出
    每次操作都打印当前时间
    
模式2 - 计时模式:
    等待串口输入秒数 → 开始倒计时:
        每秒打印剩余时间
        WKUP可随时取消
    倒计时结束 → 蜂鸣器响3秒:
        WKUP可关闭蜂鸣器
    返回菜单
    
模式3 - 菜单模式:
    打印菜单选项和当前时间
    等待按键切换到其他模式(由中断处理)
```

**主循环结构：**

```c
while(1)
{
    switch(g_mode)
    {
        case 0: mode_show_time();   break;
        case 1: mode_adjust_time(); break;
        case 2: mode_countdown();   break;
        case 3:                     break;  // 菜单模式，中断处理按键
    }
}
```

**模式切换流程：**

```
        ┌───────────────────────────────────────────────┐
        │                                               │
        ▼                                               │
┌───────────────┐     KEY0      ┌───────────────┐       │
│   菜单模式(3)  │ ───────────→ │ 显示时间(0)    │ ────→ │
└───────────────┘               └───────────────┘       │
        │                                               │
        │ KEY1                                          │
        ▼                                               │
┌───────────────┐                                        │
│  调整时间(1)  │ ←─────────────────────────────────────│
└───────────────┘        WKUP退出                        │
        │                                               │
        │ WKUP退出                                       │
        │                                               │
        │ KEY2                                          │
        ▼                                               │
┌───────────────┐                                        │
│  计时模式(2)  │ ←─────────────────────────────────────│
└───────────────┘        WKUP退出                        │
        │                                               │
        └───────────────────────────────────────────────┘
```

---

## 三、模块间接口调用关系

### 3.1 初始化顺序 (main.c)

```
HAL_Init()                    // HAL库初始化
    ↓
sys_stm32_clock_init(336,8,2,7)  // 系统时钟配置为168MHz
    ↓
delay_init(168)               // 延时函数初始化
    ↓
usart_init(115200)            // 串口初始化(含printf重定向)
    ↓
led_init()                    // LED初始化
    ↓
beep_init()                   // 蜂鸣器初始化
    ↓
extix_init()                  // 外部中断初始化(含按键GPIO)
    ↓
tim2_int_init(8399,99)        // TIM2定时器初始化(含中断开启)
    ↓
delay_ms(3000)                // 延时3秒(等待串口打开)
    ↓
printf("启动信息")            // 串口打印
    ↓
print_menu()                  // 打印菜单
    ↓
while(1) { ... }              // 主循环
```

### 3.2 按键事件处理流程

```
用户按下按键
    ↓
GPIO触发外部中断
    ↓
中断服务函数 (如 KEY0_INT_IRQHandler)
    ↓
HAL_GPIO_EXTI_IRQHandler()
    ↓
HAL_GPIO_EXTI_Callback()     // 消抖 + 判断模式
    ↓
├─ 菜单模式: 直接修改 g_mode
└─ 其他模式: 设置 g_key_pressed=1, g_key_value=按键值
    ↓
主循环检测到 g_key_pressed
    ↓
执行对应模式的按键处理逻辑
    ↓
清零 g_key_pressed
```

### 3.3 时间更新流程

```
TIM2每10ms中断
    ↓
HAL_TIM_PeriodElapsedCallback()
    ↓
tim_tick++
    ↓
tim_tick >= 100?
    ↓
是 → g_second++
    ↓
进位处理: 秒→分→时
    ↓
main.c 读取 g_hour/g_minute/g_second
    ↓
printf打印时间
```

### 3.4 串口接收流程

```
串口助手发送数据 + 回车
    ↓
USART1接收中断
    ↓
HAL_UART_RxCpltCallback()
    ↓
数据存入 g_usart_rx_buf[]
    ↓
收到 '\r\n' 后设置 g_usart_rx_sta |= 0x8000
    ↓
main.c 检测到 g_usart_rx_sta & 0x8000
    ↓
parse_number_from_uart() 解析数字
    ↓
清零 g_usart_rx_sta
```

---

## 四、关键技术点

### 4.1 为什么用中断处理按键？

**优点：**
- 实时响应：按键按下立即触发，不需要轮询
- 节省CPU：主循环不需要一直检查按键状态
- 低功耗：CPU可以进入休眠模式等待中断

**缺点：**
- 代码稍复杂：需要处理中断上下文
- 共享变量：需要注意中断与主循环的变量访问

### 4.2 为什么用定时器维护时间？

**优点：**
- 精准定时：不受主循环执行时间影响
- 独立运行：时间更新不占用主循环资源
- 可靠：不会因为主循环卡顿而丢秒

**对比轮询方式：**

```c
// 轮询方式(不推荐)
uint32_t last_tick = HAL_GetTick();
while(1)
{
    if(HAL_GetTick() - last_tick >= 1000)
    {
        last_tick = HAL_GetTick();
        g_second++;
    }
    // 如果这里有耗时操作，会导致计时不准
}
```

### 4.3 printf重定向原理

标准C库的printf函数会调用fputc输出每个字符，默认输出到控制台。

在嵌入式系统中，我们重写fputc函数，让它把字符发送到串口：

```c
int fputc(int ch, FILE *f)
{
    // 等待串口发送寄存器为空
    while ((USART1->SR & 0X40) == 0);
    // 写入数据
    USART1->DR = (uint8_t)ch;
    return ch;
}
```

这样printf("Hello")就会通过串口发送"Hello"字符串。

### 4.4 状态机设计模式

本项目使用简单的状态机设计：

```
状态(模式) + 事件(按键) → 新状态
```

| 当前状态 | 事件 | 新状态 | 动作 |
|----------|------|--------|------|
| 菜单(3) | KEY0 | 显示时间(0) | 打印时间 |
| 菜单(3) | KEY1 | 调整时间(1) | 打印调整说明 |
| 菜单(3) | KEY2 | 计时模式(2) | 打印计时说明 |
| 调整时间(1) | WKUP | 菜单(3) | 保存退出 |
| 计时模式(2) | WKUP | 菜单(3) | 取消退出 |

---

## 五、文件清单与功能对照表

| 文件 | 功能 | 关键字 |
|------|------|--------|
| main.c | 主程序，状态机控制 | g_mode, mode_show_time, mode_adjust_time, mode_countdown |
| tim .c | TIM2定时器，秒级时钟 | g_hour, g_minute, g_second, HAL_TIM_PeriodElapsedCallback |
| tim.h | 定时器头文件，extern声明 | extern uint8_t g_hour/g_minute/g_second |
| exti.c | 外部中断，按键处理 | HAL_GPIO_EXTI_Callback, KEY0_INT_IRQHandler |
| exti.h | 外部中断头文件，引脚定义 | KEY0_INT_GPIO_PIN, KEY0_INT_IRQn |
| usart.c | 串口通信，printf重定向 | fputc, HAL_UART_RxCpltCallback, g_usart_rx_sta |
| usart.h | 串口头文件，缓冲区声明 | g_usart_rx_buf, USART_REC_LEN |
| key.c | 按键GPIO初始化，扫描函数 | key_init(), key_scan() |
| key.h | 按键引脚定义，返回值宏 | KEY0_PRES, KEY1_PRES, KEY2_PRES, WKUP_PRES |
| beep.c | 蜂鸣器GPIO初始化 | beep_init() |
| beep.h | 蜂鸣器控制宏 | BEEP(x), BEEP_TOGGLE() |
| led.c | LED GPIO初始化 | led_init() |
| led.h | LED控制宏 | LED0(x), LED1(x), LED0_TOGGLE() |

---

## 六、常见问题排查

### 6.1 串口无输出

1. **波特率不匹配**：确认串口助手波特率为115200
2. **串口打开晚了**：复位板子重新启动
3. **fputc未重定向**：检查usart.c中的fputc函数
4. **TX引脚未连接**：确认PA9(TX)连接正确

### 6.2 按键无反应

1. **中断未初始化**：确认extix_init()已调用
2. **中断回调未实现**：检查HAL_GPIO_EXTI_Callback
3. **按键引脚定义错误**：核对key.h中的引脚定义

### 6.3 时间不更新

1. **TIM2中断未开启**：确认HAL_TIM_Base_Start_IT已调用
2. **中断回调未实现**：检查HAL_TIM_PeriodElapsedCallback
3. **定时器参数错误**：确认psc=8399, arr=99

### 6.4 倒计时输入无反应

1. **串口接收中断未开启**：确认HAL_UART_Receive_IT已调用
2. **未按回车**：串口输入后需要按回车确认
3. **g_usart_rx_sta未清零**：检查解析完成后是否清零

---

## 七、总结

本项目实现了一个完整的时钟系统，包含以下核心技术：

1. **定时器中断**：TIM2实现秒级时钟，精准可靠
2. **外部中断**：按键实时响应，不占用CPU资源
3. **串口通信**：printf重定向输出，中断接收输入
4. **状态机设计**：四大模式切换，逻辑清晰
5. **模块化设计**：各功能独立封装，易于维护

通过学习这个项目，可以掌握STM32 HAL库的基本使用方法，包括GPIO、定时器、串口、中断等核心外设的配置和编程技巧。
