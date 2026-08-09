# 智能可伸缩应急避险舱控制器原型

这是“智能可伸缩应急避险舱”项目的可复现软件原型。项目来源于挑战杯科技发明制作类方案，重点复现避险舱控制部分：本地触发、远程串口触发、传感器触发、展开/收回状态机、限位保护、急停和故障恢复。

## 项目边界

- 原始项目包含避险舱结构方案、SolidWorks 建模思路和 Arduino 控制设想。
- 本仓库补齐了可阅读、可测试的 Arduino 固件和控制逻辑模拟器。
- 当前工作区没有连接真实 Arduino、驱动电机或完整结构样机，因此不能把本仓库描述为已经完成真实硬件量产或现场抗震验证。

## 技术栈

- 固件：Arduino C++，串口命令，有限状态机
- 模拟器：Python 3 标准库
- 验证：Python `unittest`
- 结构协同：SolidWorks 模型由原始项目负责，本仓库用接口和状态协议描述软硬件边界

## 控制状态

```text
IDLE -> DEPLOYING -> DEPLOYED -> RETRACTING -> IDLE
  |          |            |            |
  +----------+------------+------------+--> FAULT
```

- `IDLE`：收回状态，可以接受展开命令。
- `DEPLOYING`：电机正向运行，直到展开限位触发。
- `DEPLOYED`：展开完成，可以接受收回命令。
- `RETRACTING`：电机反向运行，直到收回限位触发。
- `FAULT`：传感器冲突、运行超时或异常输入，需要人工复位。
- `EMERGENCY_STOP`：急停状态，立即关闭电机输出。

## Arduino 接线约定

| 信号 | Arduino 引脚 | 说明 |
| --- | ---: | --- |
| 电机正向继电器 | 5 | 与反向继电器互斥 |
| 电机反向继电器 | 6 | 与正向继电器互斥 |
| 展开限位 | 7 | `LOW` 表示触发 |
| 收回限位 | 8 | `LOW` 表示触发 |
| 本地触发按钮 | 9 | `LOW` 表示按下 |
| 急停按钮 | 10 | `LOW` 表示急停 |
| 火灾传感器 | 11 | `LOW` 表示触发 |
| 震动/地震传感器 | 12 | `HIGH` 表示触发 |
| 蜂鸣器 | 3 | 状态提示 |
| 状态 LED | 13 | 板载 LED |

实际接线时必须使用合适的电机驱动器、继电器互锁、电源隔离和机械限位。Arduino 引脚不能直接驱动大功率电机。

## 串口协议

串口参数：`115200 8N1`，每条命令以换行结束。

| 命令 | 作用 |
| --- | --- |
| `STATUS` | 返回当前状态和故障信息 |
| `DEPLOY` | 请求展开 |
| `RETRACT` | 请求收回 |
| `STOP` | 急停 |
| `RESET` | 清除急停或故障 |
| `PING` | 返回 `PONG` |

示例：

```text
> DEPLOY
< OK DEPLOYING
> STATUS
< STATE DEPLOYING FAULT NONE
```

## 运行模拟器

```powershell
cd E:\chatgptxiangmu\projects\smart-expandable-emergency-shelter
python simulator\shelter_controller.py
```

模拟器支持输入 `deploy`、`retract`、`stop`、`reset`、`extend-limit`、`retract-limit`、`fire`、`quake` 和 `status`。

运行测试：

```powershell
python -m unittest discover -s tests -v
```

## 面试时的准确说法

可以说：我参与了应急避险舱项目的控制方案设计和原理验证，负责把触发条件、执行机构和限位保护抽象成状态机，并补充了 Arduino 控制原型。

不要说：已经完成真实地震环境验证、远程公网控制或产品化量产。当前仓库可以证明控制逻辑和软件工程能力，真机效果需要在实际器件和样机上继续验证。
