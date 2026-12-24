# 目录：

## 一、项目总览

### 1.1 项目链接

### 1.2.框架介绍

## 二、bsp层

### 2.1.蜂鸣器\buzzer

### 2.2.彩灯\led

### 2.3.串口\UART

### 2.4.can通信

### 2.5.陀螺仪\bmi088

### 2.6.计时\time

## 三、app层

### 3.1.PID

### 3.2.ins角解算

### 3.3.main

### 3.4.Task_create

### 3.5.任务\freeRTOS

3.5.1.task_status

3.5.2.motor_send

### 3.6.vofa接收

## 四、components层

### 4.1.电机\motor

4.1.1.dji电机

4.1.2.dm电机

### 4.2.遥控器\remote



# --------------------------正文--------------------------




# 1.1.项目链接

GitHub: [GitHub - xiaoT487/em2: the second exam · GitHub](https://github.com/xiaoT487/em2/tree/main)

**1.克隆代码：**  ```shell git clone https://github.com/xiaoT487/em2``` 复制代码到终端

**2.点击`miao2.ioc`生成代码**

**3.`Core/Src/freertos.c` 里的 `user_main` 是 `__weak` 的，实际跑的是 `user_config/app/main/user_main.c` 里的那个，不用删**





# 1.2.框架介绍

>## 所有自建文件均在`user_config`中

>### 1.`bsp`层：

框架中的底层，主要是一些单片机的基本功能的封装，**包含：**

- 蜂鸣器

- led

- 串口

- can通信

- 陀螺仪

- 计时



>### 2.`app`层：

框架中的应用层，通常是一些需要算法或者任务功能实现的代码，**包含：**

- 任务（main / Task_create / freeRTOS）

- pid

- ins角解析

- vofa数据接收



>### 3.`components`层：

外接设备层，需要通过各种方式去外接一些设备，**包含：**

- 电机

- 遥控器



# 2.1.蜂鸣器\buzzer



> 位置：`user_config/bsp/buzzer`。用 TIM12 的 CH2  PWM 控制蜂鸣器，占空比管音量，频率管音调。



-  `buzzer_alarm(int loudness, int frequency)`：让蜂鸣器响。`loudness` 是 0~100 的音量，超了自动卡到 0 或 100，再按 `buzzer_loudness_max`（249）换算成比较值；`frequency` 是 0~10000 的自动重装值，决定音调高低，超了也会被卡住。要关声音就传 `loudness = 0`。



# 2.2.彩灯\led



> 位置：`user_config/bsp/ws2812`。用 SPI6 的波形去凑 WS2812 的 0/1 码，一个 SPI 字节顶一个码位，一次点一颗灯。



-  `WS2812_Ctrl(uint8_t r, uint8_t g, uint8_t b)`：按 GRB 顺序把 24 位颜色拆成 24 个 SPI 字节发出去，发完再补一截低电平当复位，灯就变成指定颜色。

-  `led_control(led_color color, uint8_t bright)`：把枚举颜色（`red`/`green`/`blue` 这些）按 `bright` 的百分比调整亮度，再交给 `WS2812_Ctrl` 显示。

-  `WS2812_Breath_Rainbow(uint8_t bright)`：彩色呼吸灯，在任务里按固定周期反复调。

-  `WS2812_Breath_Color(led_color color, uint8_t bright)`：单色呼吸灯。颜色固定，只有亮度在起伏。

-  `WS2812_Breath_Reset(void)`：把呼吸灯清 0，让下一次呼吸从最暗处重新开始。



# 2.3.串口\UART



> 位置：`user_config/bsp/uart`。在 HAL 串口上又包了一层：采用 DMA 空闲中断加环形缓冲，发送分阻塞和异步两套。`uart.c` 管外设，`buffer.c` 管缓冲。



## uart.c



-  `uart_init(void)`：把 uart1/2/3/5/7/10 全部初始化，并给每一路先开一次空闲中断接收，之后每收完一次会在中断回调里写进环形缓冲并自己续接收。

-  `UART_send(uart_type device, uint8_t *data, uint16_t length)`：阻塞发送。直接调 HAL 的发送函数，发完才返回，适合开机打印这种不急的地方。

-  `UART_send_async(uart_type device, uint8_t *data, uint16_t length)`：异步发送。数据先写进这一路的发送环形缓冲（放不下就整条丢掉），没在发就立刻用 DMA 往外发，调用完立刻返回；一帧发完在中断里把读指针往前挪，再接着发缓冲里剩下的。写缓冲和启动发送都在关中断里做。

-  `UART_send_char(uart_type device, char *data, ...)`：像 `printf` 那样格式化一串字符（`vsnprintf` 到内部 256 字节缓冲）再阻塞发出去。

-  `UART_receive(uart_type device)`：启动或重启某一路的 DMA 空闲中断接收，把数据收进内部的 `rx_dma` 缓冲（128 字节）。



## buffer.c



-  `Command_tx_Write` / `Command_rx_Write`：往发送、接收环形缓冲里写一段数据。空间不够就整段丢掉返回 0，够就写进去，跨过缓冲末尾会自动绕回开头。

-  `Command_rx_ReadData`：从接收缓冲里取指定长度的数据到自己的数组，同时把读指针往后挪，返回实际取到的字节数。

-  `Command_rx_Read` / `Command_tx_Read`：按下标读缓冲里的一个字节，纯读，不动指针。

-  `Command_rx_Peek`：从读指针往后偏移几个字节偷看一个值，指针不动，判帧头的时候好用。

-  `Command_tx_GetContinuous`：返回从读指针到缓冲区末尾这一段连续数据的长度，同时把首地址给出来，专门给 DMA 一次性发送用，免得一帧数据跨过缓冲末尾。

-  `Command_tx_GetLength` / `Command_rx_GetLength`：返回缓冲里还有多少字节没被读走。

-  `Command_tx_GetRemain` / `Command_rx_GetRemain`：返回缓冲里还能再写多少字节。

-  `Command_tx_AddReadIndex` / `Command_rx_AddReadIndex`：把读指针往后挪指定长度，表示这批数据已经用完或者已经发完。

-  `clear_rx_buffer`：把接收读指针直接追到写指针，相当于把没读的数据全丢掉。



# 2.4.can通信



> 位置：`user_config/bsp/can`。在 FDCAN 外面包了一层“按 ID 注册回调”的用法：注册过的 ID 才收，收到自动进对应函数。现在有 `can1` / `can2` / `can3` 三路，每路最多挂 24 个 ID。



-  `can_init(can_type device)`：把这一路 FDCAN 的 FIFO0 和 FIFO1 新消息中断都打开，全局过滤器设成全拒收（只认后面单独注册的那几条），然后启动 CAN。接收回调目前只处理了 FIFO0。

-  `can_id_register(can_type device, uint32_t id, can_callback func)`：给一个 ID 注册接收回调。内部加一条只放行这个 ID 的过滤器到 FIFO0，再把 ID 和回调存进表里。成功返回 `OK`，重复注册、超数量、空回调、ID 超过 0x7FF 会返回对应错误码，过滤器下发失败返回 `REGISTER_ERROR`。

-  `can_send(can_type device, uint32_t id, const uint8_t *data, uint32_t len)`：发一帧标准帧。长度 ≤8 走经典 CAN，>8 自动开 BRS 走 CAN FD（只认 12/16/20/24/32/48/64 这几个 FD 长度，其他长度直接返回 `LEN_ERROR`）；空数据或者 ID 越界也会直接报错，不会发出去。



# 2.5.陀螺仪\bmi088



> 位置：`user_config/bsp/imu`。`imu.c` 是对外的一层，`bmi088` 文件夹里是驱动本体（**移植自带驱动文件**）：`BMI088driver.c` 管寄存器和数据换算，`BMI088Middleware.c` 管 SPI、片选和延时。



## imu.c



-  `imu_read(imu_data *imu_data)`：读一次 BMI088，把角速度、加速度、温度一起填进结构体。上层只管拿数据，不用碰寄存器。



## BMI088driver.c



-  `BMI088_init(void)`：传感器总初始化。先调中间件的 GPIO 和通信初始化，再依次初始化加速度计和陀螺仪，返回错误码，0 表示全线正常。

-  `bmi088_accel_init(void)`：加速度计初始化。先读两次 CHIP ID 确认通信通，再软复位、校验型号，然后把量程、输出速率、中断这些 6 个配置寄存器逐个写进去并回读比对，哪一步不对就返回对应错误码。

-  `bmi088_gyro_init(void)`：陀螺仪初始化。流程和加速度计一样，写的是陀螺仪的 6 个配置寄存器（量程 2000dps、带宽 116Hz 这些）。

-  `BMI088_read(float gyro[3], float accel[3], float *temperate)`：读一次原始数据。加速度和角速度按量程系数换算成物理量，温度按手册公式换算。读之前先清零，SPI 挂了也不会把栈上的垃圾值送进解算。



## BMI088Middleware.c



-  `BMI088_GPIO_init(void)`：上电先把加速度计和陀螺仪两路片选都拉高，防止两个 die 同时挂在 MISO 上打架。

-  `BMI088_com_init(void)`：通信初始化。SPI 在 CubeMX 里已经配好了，这里留的是空实现。

-  `BMI088_delay_us(uint16_t us)` / `BMI088_delay_ms(uint16_t ms)`：微秒和毫秒延时。用内核的 DWT 周期计数器数数，调度器还没启动的时候也能用，不依赖 SysTick 和 HAL 时基。

-  `BMI088_ACCEL_NS_L(void)` / `BMI088_ACCEL_NS_H(void)`：加速度计片选拉低、拉高。

-  `BMI088_GYRO_NS_L(void)` / `BMI088_GYRO_NS_H(void)`：陀螺仪片选拉低、拉高。

-  `BMI088_read_write_byte(uint8_t txdata)`：SPI 收发一个字节，返回同时收到的那个字节。超时 1ms，失败直接返回 0。



# 2.6.计时\time



> 位置：`user_config/bsp/time`。用 `HAL_GetTick()` 给每个名字记“上一次更新时间”和“两次更新的间隔”，拿来判断某路数据是不是更新变慢或者掉线。最多登记 `TIME_MAX_NUM`（16）个名字。



-  `create_time_name(const char *name)`：登记一个要监测的名字（内部 32 字节数组，超长截断），重名就不重复登记，最多 16 个。

-  `time_update(const char *name)`：喂一次时间。把原来的 `update_time` 挪给 `last_time`，记下新的 `HAL_GetTick()`，再算出两次之间的间隔 `interval_time`（第一次喂时间隔记 0）。

-  `time_check(const char *name, uint32_t time_out)`：查状态。名字没登记返回 `NOT_FOUND`；最近一次更新间隔大于 `time_out` 返回 `TIMEOUT`（数据来慢了）；距离上次更新时间超过 `time_out` 返回 `DISCONNECTED`（断联）；都正常返回 `NORMAL`，同时把结果写回 `status`。

-  `time_get(const char *name)`：把该名字对应的 `time_s` 整个拷一份返回，找不到给一个全 0 的结构体。



# 3.1.PID



> 位置：`user_config/app/PID`。位置式 PID 加一个一阶低通滤波，速度环、角度环、电流环各用一组 `pid_type`。



-  `PID_Init(pid_type *pid, kp, ki, kd, integral_max, integral_min, derivative_max, derivative_min, sampling_time, max_output)`：把参数和内部状态（误差、积分、微分）一次性写进 `pid_type`，做完初始化。

-  `PID_CALCULATE(pid_type *pid, double target, double current)`：算一次 PID。先算误差，再算积分和微分（都按上下限限幅），输出 `kp*e + ki*∫e + kd*de`，最后按 `max_output` 正负限幅后返回。

-  `speed_filtering_init(motor_type device, double SPEED_LPF_ALPHA_input)`：给某个电机设速度低通滤波系数，系数越小越平滑，代价是反应越慢。

-  `speed_filtering(motor_type device, double speed_input)`：对速度做一阶低通滤波，返回滤波后的值。第一次调用直接拿输入当初始值，不会从 0 慢慢爬上来。



# 3.2.ins角解算



> 位置：`user_config/app/ins`。BMI088 加 Mahony 互补滤波，输出四元数和 roll/pitch/yaw，自带一次上电零偏校准，另外带个串口控制台。解算任务在 `app/main/user_main.c` 里用 `TASK_DEFINE`/`TASK_START` 创建，不在这个模块里建了（`ins.h` 里那个 `ins_task_start()` 是以前留下的声明，miao2 的 `ins.c` 里没有实现，别调）。



-  `ins_init(void)`：初始化 BMI088，成功后就进入上电自动校准（采 1500 个点，板子得放平别动）。必须在 SPI2 和 GPIO 初始化之后调用。BMI088 没起来会记下错误码，状态停在错误。

-  `ins_task(void *argument)`：解算任务本体，1kHz 一拍（`user_config/app/main/user_main.c` 里定义）。读 IMU → 校准阶段累加陀螺零偏 → 校准完把零偏减掉，用 Mahony 把加速度的修正量揉进四元数，积分出姿态再换算成欧拉角 → 每个周期在临界区发布一份数据快照。串口控制台（10ms 轮询，命令有 `help`/`cali`/`watch`/`test`/`config`/`zero`/`status`，走 uart1）和 `watch` 打开后 10Hz 的状态输出也挂在它里面跑。

-  `ins_status(void)`：查当前状态：上电校准中、手动校准中、就绪、错误。

-  `ins_error_code(void)`：查 BMI088 初始化失败时的错误码。

-  `ins_get_data(ins_data_t *out)`：在临界区里完整拷一份数据出来。别的任务要姿态就用这个，不会读到写了一半的数据。

-  `ins_data(void)`：直接返回内部数据指针（`const`），主要方便调试器里看，任务里别用。

-  `ins_start_manual_calibration(void)`：重新做一次手动零偏校准，采 10000 个点，比上电那次更稳；没初始化或者处于错误状态会直接拒绝。

-  `ins_zero_yaw(void)`：把当前航向记成 0，四元数不动，`yaw` 和 `yaw_total_angle` 从这个位置重新算（只有就绪状态才生效）。



# 3.3.main



> 位置：`user_config/app/main`。`user_main.c` 是整个框架的入口任务，把程序自带的main.c架空了，`Core/Src/freertos.c` 里 CubeMX 只建了这一个任务（`user_main`，栈 4KB），创建时给最高优先级，为的是把初始化先完成，不被其他优先级更高的任务抢占时间片，初始化完成后再自降优先级。剩下任务都在这里用宏自己建。



-  `user_main(void *argument)`：入口任务。Init 区先调 `can_init(can1)`，然后依次启动 `task_status`、`ins_task`、`motor_send` 三个任务（`TASK_DEFINE` 的栈分别是 128/512/128 字，优先级都是 Normal），最后把自己的优先级降到 `osPriorityNormal`，在 `while(1)` 里 `osDelay(1)` 空转。（现在 `uart_init()`、`ins_init()` 还没挂进来，要用串口和 INS 得自己补到 Init 区并加对应的头文件。）



# 3.4.Task_create



> 位置：`user_config/app/Task_create`。两个宏，把 CMSIS-OS2 建任务的样板代码收起来，`user_main.c` 里一行定义一个任务。



-  `TASK_DEFINE(fn, prio, stack_words)`：定义一个任务。展开后自动声明任务函数 `void fn(void *argument)`，定义线程句柄 `fn##_mainHandle` 和静态属性 `fn##_attributes`；任务名就是函数名，栈大小按“字”填（内部乘 4 变成字节）。

-  `TASK_START(fn)`：调 `osThreadNew(fn, NULL, &fn##_attributes)` 把任务真正建出来，句柄存进 `fn##_mainHandle`。



# 3.5.任务\freeRTOS



> 位置：`user_config/app/freeRTOS`。状态灯任务 `task_status` 在这里；`motor_send` 的代码在 `components/motor/motor_send.c`，也放一起写了。任务本身都是在 `app/main/user_main.c` 里用 `TASK_DEFINE`/`TASK_START` 建的。



## 3.5.1.task_status



-  `status_error(void)`：把内部错误标志置 1，状态灯任务切到报错闪烁。

-  `status_normal(void)`：把错误标志清 0，回到彩色呼吸灯。

-  `task_status(void *argument)`：状态灯任务本体。开机先绿灯亮一下加一声 30 音量的短鸣，250ms 后熄灭；之后死循环：错误标志为 1 就红灯加蜂鸣器闪两下（每次 50ms，然后灭 50ms），正常就跑 `WS2812_Breath_Rainbow(100)`，每 15ms 推一帧。



## 3.5.2.motor_send



-  `motor_send(void *argument)`：电机发送任务，1ms 一拍。每拍先把每一路 CAN 上的 5 个 DJI 控制帧（`dji_id_map[0..4]` 对应的 `dji_can_tx_buffer[i][j]`）全发一遍；再把这一路 CAN 上 `dm_can_tx_used` 标了 true 的 DM 帧发出去，发完把标记清掉。



# 3.6.vofa接收



> 位置：`user_config/app/vofa`。从串口接收缓冲里按“4 字节帧头 + 数据 + 4 字节帧尾”的格式切一帧出来，适合上位机或者串口助手发自定义帧。



-  `vofa_getchar(uart_type device, const char *head, const char *tail)`：在 `device` 的接收缓冲里找一帧。`head` 和 `tail` 各传 4 个字节（可以是带 `0x00` 的二进制，内部没用 `strlen`）。找到后把帧头帧尾去掉，返回内部静态缓冲区里的数据（已补 `'\0'`）；没找到完整帧返回 `"error"`。数据区至少要 1 字节。没找到帧头会把前面的垃圾丢掉、末尾留 3 字节防止帧头被拆成两次到达；找到帧头但帧尾还没收全会保留数据、返回 `"error"` 等下次再调。返回的指针是静态缓冲，下次调用会覆盖，拿到后赶紧处理。



> 小限制：数据区里如果正好出现和 `tail` 一样的 4 字节序列，会被当成帧尾提前截断，但是概率和哈基米统治地球的概率差不多。



# 4.1.电机\motor



> 位置：`user_config/components/motor`。DJI 和达妙各一个文件夹，`motor_send.c` 是统一的发送任务。两家都挂在 bsp 层的 CAN 上，接收统一走 ID 回调；模块里只管把指令填进发送表，真正的 CAN 发送都交给 `motor_send` 任务每 1ms 统一发。电机都按“名字 + CAN 口”查找，每一路 CAN 最多挂 4 台。



## 4.1.1.dji电机



-  `dji_motor_create(const char *name, dji_model model, uint8_t id, can_type can_port, dji_ctrl_mode mode)`：创建一条 DJI 电机。名字重复直接忽略；ID 只能是 1~8，而且 GM6020 不能用 8；按型号、控制模式和 ID 算出控制帧 ID 和反馈帧 ID（GM6020 电压模式 ID<5 是 0x1FF、否则 0x2FF，电流模式是 0x1FE/0x2FE，反馈 0x204+id；M3508/M2006 控制帧 ID<5 是 0x200、否则 0x1FF，反馈 0x200+id），再填进这一路 CAN 的设备表。

-  `dji_motor_Init(const char *name, can_type can_port)`：按名字找电机，把反馈 ID 注册到 CAN，之后收到反馈自动进回调解析，同时把 `enabled` 置 true；已经使能过就直接返回。

-  `dji_motor_update(const char *name, can_type can_port, float output)`：把输出转成 `int16_t`，按 ID 对应的槽位写进 `dji_can_tx_buffer[can_port][cid][2*mid-2..2*mid-1]`（高字节在前）。只改发送缓冲，不会立刻发出去，要等 `motor_send` 任务统一发。

-  `dji_motor_can_callback(can_type device, uint32_t id, const uint8_t *data, size_t len)`：CAN 接收回调。按反馈 ID 找到对应电机，把 8 个字节拆成 `angle`、`speed`、`current`、`temp` 存进 `feedback`（都是原始码值，没换算成物理量）。



## 4.1.2.dm电机



-  `dm_motor_create(const char *name, can_type port, dm_model model, dm_ctrl_mode ctrl_mode, uint8_t slave_id, uint8_t master_id, float p_max, float v_max, float t_max)`：创建一条达妙电机。按控制模式算控制帧 ID（MIT 用 `slave_id`，位置速度是 `0x100+slave_id`，速度是 `0x200+slave_id`），把 `master_id` 当反馈 ID，再存好位置、速度、力矩三个量程，登记进设备表。

-  `dm_motor_Init(const char *name, can_type port)`：按名字找电机，把反馈 ID 注册到 CAN，再往发送表里塞一帧 8 字节的使能帧（`FF FF FF FF FF FF FF FC`），`enabled` 置 true；真正的发送由 `motor_send` 任务做。

-  `dm_motor_update_speed(const char *name, can_type port, float speed)`：速度模式。把一个 float 速度原样塞进 8 字节数据写进发送表；模式不对或者没使能直接忽略。

-  `dm_motor_update_pos_speed(const char *name, can_type port, float position, float speed)`：位置速度模式。前 4 个字节是 float 位置，后 4 个字节是 float 速度。

-  `dm_motor_update_mit(const char *name, can_type port, float position, float speed, float kp, float kd, float torque)`：MIT 模式。把 5 个量按各自量程编码成 8 个字节（位置 16 位，速度、kp、kd、力矩各 12 位）写进发送表。

-  `dm_motor_can_callback(can_type device, uint32_t id, const uint8_t *data, size_t len)`：反馈回调。按反馈 ID 找到电机，拆出错误码、电机 ID、位置、速度、力矩和 MOS 管、线圈两路温度存进 `feedback`（原始码值，没有按量程换算成物理量）。



# 4.2.遥控器\remote



> 位置：`user_config/components/remote`。一套代码兼容 HT-10A 和 DR16 两种遥控器，都接在 uart5 上，切换类型的时候顺手把串口初始化参数改成对应协议的。miao2 里没有单独的接收任务，解析入口是 `remote_rx_callback()`，由外面把串口收到的数据喂进来。



-  `remote_type_switch(remote_type type)`：切换遥控器类型。HT-10A 用 100000 波特率、9 位数据、无校验、2 停止位；DR16 用 100000 波特率、8 位数据、偶校验、1 停止位。改完 `huart5` 的参数会先中止接收、重新 `HAL_UART_Init`，再用 `UART_receive(uart5)` 重新开接收。

-  `receive_remote_type(void)`：返回当前用的是哪种遥控器（`NOT_INIT`/`HT_10A`/`DR16`）。

-  `ht_10a_feedback_prt_send(void)`：取 HT-10A 的原始数据，16 个通道的原始值加一个在线标志（关中断拷贝一份）。

-  `ht_10a_feedback_send(void)`：取 HT-10A 整理后的数据，左右摇杆、四个拨杆、两个旋钮，还有收发时间戳（同样关中断拷贝）。

-  `dr16_feedback_prt_send(void)`：取 DR16 解析出来的 13 个通道值加时间戳（关中断拷贝）。

-  `remote_rx_callback(uint8_t *data, uint16_t size)`：接收解析。HT-10A 在数据里找 0x0F 帧头，往后取 24 字节解出 16 个通道和在线标志，再做一次通道整理；DR16 每 18 字节一帧直接解。解出来的数据存在静态变量里，上面几个 `_send()` 函数就是往外取这些数据的。

# --------------------完结撒花！！！-------------------