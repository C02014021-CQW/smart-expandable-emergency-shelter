# 控制协议与软硬件边界

## 输入

- `LOCAL_DEPLOY`：本地触发按钮。
- `FIRE_ALARM`：火灾传感器。
- `QUAKE_ALARM`：震动/地震传感器。
- `REMOTE_DEPLOY`：串口或上位机发送 `DEPLOY`。
- `REMOTE_RETRACT`：串口或上位机发送 `RETRACT`。
- `EMERGENCY_STOP`：急停按钮。
- `EXTENDED_LIMIT`：展开到位限位。
- `RETRACTED_LIMIT`：收回到位限位。

## 输出

- `MOTOR_EXTEND`：展开方向电机输出。
- `MOTOR_RETRACT`：收回方向电机输出。
- `BUZZER`：状态提示。
- `STATUS_LED`：运行状态指示。
- 串口状态行：供上位机或测试工具读取。

## 故障优先级

```text
急停 > 限位冲突 > 超时 > 正常命令
```

故障发生后输出必须先回到安全状态，即两个电机方向全部关闭。除人工 `RESET` 外，控制器不应自动清除故障。
