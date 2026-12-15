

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

## 三、app层

### 3.1.PID

### 3.2.ins角解算

### 3.3.任务\freeRTOS

3.3.1.motor_ctrl

3.3.2.community

3.3.3.task_status

## 四、components层

### 4.1.电机\motor

4.1.1.dji电机

4.1.2.dm电机

### 4.2.遥控器\remote

  
  

# --------------------------正文--------------------------

  
  

# 1.1.项目链接

GitHub: [GitHub - xiaoT487/em2: the second exam · GitHub](https://github.com/xiaoT487/em2/tree/main)

**1.克隆代码：**  ```shell git clone https://github.com/xiaoT487/em2``` 复制代码到终端

**2.点击`.ioc`生成代码**

**3.删除`freeRTOS.c`里的默认生成`Start`函数**

  
  
  

# 1.2.框架介绍

>## 所有自建文件均在`user_config`中

>### 1.`bsp`层：

框架中的底层，主要是一些单片机的基本功能的封装，**包含：**

- 蜂鸣器

- led

- 串口

- can通信

- 陀螺仪

  

>### 2.`app`层：

框架中的应用层，通常是一些需要算法或者任务功能实现的代码，**包含：**

- 任务

- pid

- ins角解析

  

>### 3,`components`层：

外接设备层，需要通过各种方式去外接一些设备，**包含：**

- 电机

- 遥控器

  

# 2.1.蜂鸣器\buzzer

  

> 位置：`user_config/bsp/buzzer`。用 TIM12 的 CH2  PWM 控制蜂鸣器，占空比管音量，频率管音调。

  

-  `buzzer_alarm(int loudness, int frequency)`：让蜂鸣器响。`loudness` 是 0~100 的音量，超了自动卡到 0 或 100；`frequency` 写进自动重装寄存器，决定音调高低。要关声音就传 `loudness = 0`。

  

# 2.2.彩灯\led

  

> 位置：`user_config/bsp/ws2812`。用 SPI6 的波形去凑 WS2812 的 0/1 码，一个 SPI 字节顶一个码位，一次点一颗灯。

  

-  `WS2812_Ctrl(uint8_t r, uint8_t g, uint8_t b)`：按 GRB 顺序把 24 位颜色拆成 24 个 SPI 字节发出去，发完再补一截低电平当复位，灯就变成指定颜色。

-  `led_control(led_color color, uint8_t bright)`：把枚举颜色（`red`/`green`/`blue` 这些）按 `bright` 的百分比缩一遍亮度，再交给 `WS2812_Ctrl` 显示。

-  `WS2812_Breath_Rainbow(uint8_t bright)`：彩色呼吸灯。亮度按查表曲线起伏，颜色同时在色相环上慢慢转，得在任务里按固定周期反复调。

-  `WS2812_Breath_Color(led_color color, uint8_t bright)`：单色呼吸灯。颜色固定，只有亮度在起伏。

-  `WS2812_Breath_Reset(void)`：把呼吸和色相的相位清 0，让下一次呼吸从最暗处重新开始。

  

# 2.3.串口\UART

  

> 位置：`user_config/bsp/usart`。在 HAL 串口上又包了一层：接收走 DMA 空闲中断加环形缓冲，发送分阻塞和异步两套。`uart.c` 管外设，`buffer.c` 管缓冲。

  

## uart.c

  

-  `uart_init(void)`：把 uart1/2/3/5/7/10 全部初始化，并给每一路先开一次空闲中断接收，之后由中断回调自己续接收。

-  `UART_send(uart_type device, uint8_t *data, uint16_t length)`：阻塞发送。直接调 HAL 的发送函数，发完才返回，适合开机打印这种不急的地方。

-  `UART_send_async(uart_type device, uint8_t *data, uint16_t length)`：异步发送。数据先写进这一路的发送环形缓冲，再用 DMA 往外发，调用完立刻返回；一帧发完在中断里自动接着发缓冲里剩下的。

-  `UART_receive(uart_type device)`：启动或重启某一路的 DMA 空闲中断接收，把数据收进内部的 `rx_dma` 缓冲。

  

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

  

> 位置：`user_config/bsp/can`。在 FDCAN 外面包了一层“按 ID 注册回调”的用法：注册过的 ID 才收，收到自动进对应函数。

  

-  `can_init(can_type device)`：打开这一路 FDCAN 的 FIFO0 新消息中断，全局过滤器设成全拒收（只认后面单独注册的那几条），然后启动 CAN。

-  `can_id_register(can_type device, uint32_t id, can_callback func)`：给一个 ID 注册接收回调。内部加一条只放行这个 ID 的过滤器到 FIFO0，再把 ID 和回调存进表里。成功返回 `OK`，重复注册、超数量、ID 越界会返回对应错误码。

-  `can_send(can_type device, uint32_t id, const uint8_t *data, uint32_t len)`：发一帧标准帧。长度 ≤8 走经典 CAN，>8 自动开 BRS 走 CAN FD；长度非法或者 ID 越界直接返回错误码，不会发出去。

  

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

  

# 3.1.PID

  

> 位置：`user_config/app/PID`。位置式 PID 加一个一阶低通滤波，速度环、角度环、电流环各用一组 `pid_type`。

  

-  `PID_Init(pid_type *pid, kp, ki, kd, integral_max, integral_min, derivative_max, derivative_min, sampling_time, max_output)`：把参数和内部状态（误差、积分、微分）一次性写进 `pid_type`，做完初始化。

-  `PID_CALCULATE(pid_type *pid, double target, double current)`：算一次 PID。先算误差，再算积分和微分（都按上下限限幅），输出 `kp*e + ki*∫e + kd*de`，最后按 `max_output` 正负限幅后返回。

-  `speed_filtering_init(motor_type device, double SPEED_LPF_ALPHA_input)`：给某个电机设速度低通滤波系数，系数越小越平滑，代价是反应越慢。

-  `speed_filtering(motor_type device, double speed_input)`：对速度做一阶低通滤波，返回滤波后的值。第一次调用直接拿输入当初始值，不会从 0 慢慢爬上来。

  

# 3.2.ins角解算

  

> 位置：`user_config/app/ins`。BMI088 加 Mahony 互补滤波，输出四元数和 roll/pitch/yaw，自带一次上电零偏校准，另外带个串口控制台。

  

-  `ins_init(void)`：初始化 BMI088，成功后就进入上电自动校准（采 1500 个点，板子得放平别动）。必须在 SPI2 和 GPIO 初始化之后调用。BMI088 没起来会记下错误码，状态停在错误。

-  `ins_task_start(void)`：创建解算任务，1kHz，优先级比普通任务高一点。

-  `ins_task(void *argument)`：解算任务本体。读 IMU → 校准阶段累加陀螺零偏 → 校准完把零偏减掉，用 Mahony 把加速度的修正量揉进四元数，积分出姿态再换算成欧拉角 → 每个周期发布一份数据快照。串口控制台和 10Hz 的状态输出也挂在它里面跑。

-  `ins_status(void)`：查当前状态：上电校准中、手动校准中、就绪、错误。

-  `ins_error_code(void)`：查 BMI088 初始化失败时的错误码。

-  `ins_get_data(ins_data_t *out)`：在临界区里完整拷一份数据出来。别的任务要姿态就用这个，不会读到写了一半的数据。

-  `ins_data(void)`：直接返回内部数据指针，主要方便调试器里看，任务里别用。

-  `ins_start_manual_calibration(void)`：重新做一次手动零偏校准，采 10000 个点，比上电那次更稳。

-  `ins_zero_yaw(void)`：把当前航向记成 0，四元数不动，`yaw` 和累计角度从这个位置重新算。

  

# 3.3.任务\freeRTOS

  

> 位置：`user_config/app/freeRTOS`。`freertos.c` 里用 CubeMX 建了 4 个任务，ins 的解算任务是单独在 `ins_task_start()` 里创建的。

  

## 3.3.1.motor_ctrl

  

-  `Startmotor_ctrl(void *argument)`：电机控制任务，1ms 一拍，负责DJI 和 DM 电机从创建、初始化、使能到发指令的一整套流程。

  

## 3.3.2.communication

  

-  `StartCommunication(void *argument)`：通信任务。例如：按当前遥控器类型（HT-10A / DR16）把解析好的通道值拼成一行逗号分隔的字符串，用 uart1 异步发出去，50ms 一次，主要给串口助手或者上位机看遥控器数据。（其实有时候can也能发

  

## 3.3.3.task_status

  

-  `task_start(void)`：标记任务开始。`task_busy` 和 `task_link` 置 1，状态灯任务从呼吸灯切到“进行中”。

-  `task_end(task_result task_result)`：标记任务结束。`TASK_OK` 记成功、`TASK_ERROR` 记失败，同时把 busy 和 link 清 0，状态灯任务按这个结果给反馈。

-  `Starttask_status(void *argument)`：状态灯任务本体。空闲时跑彩色呼吸灯，任务进行中亮蓝灯加一声短鸣，结束后看结果：成功绿闪一下，失败红灯加蜂鸣器连响三次。

  

# 4.1.电机\motor

  

> 位置：`user_config/components/motor`。DJI 和达妙两家电机各一个文件，都挂在 bsp 层的 CAN 上，接收统一走 ID 回调，发送按各自协议拼帧。

  

## 4.1.1.dji电机

  

-  `dji_motor_create(dji_motor *motor, const char *name, dji_model model, const uint8_t id, can_type can_port, dji_ctrl_mode mode)`：创建一条 DJI 电机。按型号和 ID 算出控制帧 ID 和反馈帧 ID（GM6020 和 M3508/M2006 的映射不一样），把名字和参数填进结构体，再把指针登记到这个 CAN 口的设备表里。

-  `dji_motor_init(dji_motor *motor)`：把这条电机的反馈 ID 注册到 CAN，之后收到反馈自动进回调解析，然后把电机置为使能。

-  `dji_motor_update(dji_motor *motor, float output)`：更新一条电机的输出值。只往控制帧缓冲里对应的两个字节写，不会立刻发出去。

-  `dji_motor_send(void)`：把各路 CAN 上用到过的控制帧一次性发出去。一帧最多带 4 个电机，所以要先 update 再统一 send。

-  `dji_motor_can_callback(can_type device, uint32_t id, const uint8_t *data, size_t len)`：CAN 接收回调。按 ID 找到对应电机，把 8 个字节拆成角度、转速、电流、温度存进状态结构体。

  

## 4.1.2.dm电机

  

-  `dm_motor_create(dm_motor *motor, const char *name, dm_model model, uint8_t slave_id, uint8_t master_id, can_type port, dm_ctrl_mode mode, float p_max, float v_max, float t_max)`：创建一条达妙电机。按从机 ID 和控制模式算出控制帧 ID，把主机 ID 当反馈 ID，再存好位置、速度、力矩三个量程，登记进设备表。

-  `dm_motor_init(dm_motor *motor)`：把反馈 ID 注册到 CAN，之后反馈自动进回调。

-  `dm_motor_reset(dm_motor *motor)`：发一帧 0xFB，让电机复位。

-  `dm_motor_enable(dm_motor *motor)` / `dm_motor_disable(dm_motor *motor)`：发 0xFC / 0xFD，使能或者失能电机，同时改内部的 `enabled` 标志。

-  `dm_motor_control_speed(dm_motor *motor, float speed)`：速度模式。把一个 float 速度直接塞进 8 字节发出去。

-  `dm_motor_control_pos_speed(dm_motor *motor, float position, float speed)`：位置速度模式。前 4 个字节是位置，后 4 个字节是速度。

-  `dm_motor_control_mit(dm_motor *motor, float position, float speed, float kp, float kd, float torque)`：MIT 模式。把 5 个量按各自量程编码成 8 个字节（位置 16 位，速度、kp、kd、力矩各 12 位）发出去。

-  `dm_motor_get_param(dm_motor *motor)`：返回这条电机的参数指针，回调里按量程换算反馈的时候用。

-  `dm_motor_can_callback(can_type device, uint32_t id, const uint8_t *data, size_t len)`：反馈回调。拆出错误码、位置、速度、力矩和两路温度，按量程换算成物理量存进状态结构体。

  

# 4.2.遥控器\remote

  

> 位置：`user_config/components/remote`。一套代码兼容 HT-10A 和 DR16 两种遥控器，都接在 uart5 上，切换类型的时候顺手把串口初始化参数改成对应协议的。

  

-  `remote_type_switch(remote_type type)`：切换遥控器类型。HT-10A 用 100000 波特率、9 位数据、2 停止位；DR16 用 8 位数据、偶校验、1 停止位。切完之后接收解析就走对应分支。

-  `receive_remote_type(void)`：返回当前用的是哪种遥控器。

-  `ht_10a_feedback_prt_send(void)`：取 HT-10A 的原始数据，16 个通道的原始值加一个在线标志。

-  `ht_10a_feedback_send(void)`：取 HT-10A 整理后的数据，左右摇杆、四个拨杆、两个旋钮，还有收发时间戳。

-  `dr16_feedback_prt_send(void)`：取 DR16 解析出来的 13 个通道值。

-  `Startremote(void *argument)`：遥控器接收任务。HT-10A 按 0x0F 帧头往后取 24 字节解包；DR16 靠串口空闲时间判断一帧收满 18 字节再解包。解出来的数据存在静态变量里，上面几个函数就是往外取这些数据。
