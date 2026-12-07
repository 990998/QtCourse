# 智能家居设备管理与场景联动（课程设计骨架）

对应 2026 秋季《Qt 应用程序开发》课程设计题库 **第 1 题**。

当前版本是一个**可运行的最小闭环**：模拟设备通过 TCP 接入、注册、心跳、上报状态，主程序用 Model/View 展示设备并下发单设备控制命令。

场景联动、SQLite、历史曲线、测试用例与报告是下一步工作，见文末清单。

## 目录结构

```
shiyan4/
├── shiyan4/                   Qt 主程序（Qt Creator 工程，监控端）
│   ├── shiyan4.pro
│   ├── core/                  协议、设备注册表、心跳超时
│   ├── net/                   QTcpServer / 每连接 Session
│   ├── model/                 设备表 Model（QAbstractTableModel）
│   └── ui/                    主窗口、设备卡片
├── DeviceSimulator/           独立模拟器（6 台虚拟设备）
├── run.bat                    一键启动
└── README.md
```

## 环境

- Qt 5.12.11（MinGW 64-bit）
- qmake + mingw32-make，无第三方库

## 构建

### Qt Creator（推荐）

分别打开并构建两个工程：

1. `shiyan4/shiyan4.pro`（就是 Qt Creator 里已经建好的那个工程）
2. `DeviceSimulator/DeviceSimulator.pro`

### 命令行

```bat
set PATH=E:\Qt\5.12.11\mingw73_64\bin;E:\Qt\Tools\mingw730_64\bin;%PATH%

cd shiyan4
mkdir build
cd build
qmake ..\shiyan4.pro
mingw32-make -j4

cd ..\..\DeviceSimulator
mkdir build
cd build
qmake ..\DeviceSimulator.pro
mingw32-make -j4
```

生成位置：

- `shiyan4/build/release/shiyan4.exe`
- `DeviceSimulator/build/release/DeviceSimulator.exe`

## 运行

1. 先启动 `shiyan4.exe`（监听 TCP 9000）。
2. 再启动 `DeviceSimulator.exe`，点“启动模拟”；或直接双击 `run.bat`（自动启动 6 台设备）。

命令行演示参数：

```bat
DeviceSimulator.exe --auto                :: 自动启动 6 台设备
DeviceSimulator.exe --auto --no-heartbeat :: 不发送心跳，用于验证离线判定
DeviceSimulator.exe --auto --no-ack       :: 收到命令不应答，用于验证超时重试
```

模拟设备：

| 设备ID | 名称 | 类型 | 房间 |
|---|---|---|---|
| light-01 | 客厅主灯 | light | 客厅 |
| light-02 | 卧室灯 | light | 卧室 |
| curtain-01 | 客厅窗帘 | curtain | 客厅 |
| ac-01 | 客厅空调 | ac | 客厅 |
| sensor-01 | 客厅温湿度 | sensor | 客厅 |
| sensor-02 | 卧室温湿度 | sensor | 卧室 |

## 通信协议

一行一条 JSON（NDJSON），UTF-8，`\n` 结尾，单帧上限 4 KB。

| 方向 | msg_type | 关键字段 |
|---|---|---|
| 设备→Qt | register | device_id, device_name, device_type, room, fw_version, heartbeat_interval, seq |
| Qt→设备 | register_ack | device_id, heartbeat_interval, server_time, seq |
| 设备→Qt | heartbeat | device_id, timestamp, seq |
| 设备→Qt | telemetry | device_id, timestamp, seq, payload |
| 设备→Qt | state | device_id, timestamp, seq, payload（执行后的真实状态） |
| Qt→设备 | command | device_id, command, params, seq, timestamp |
| 设备→Qt | command_ack | device_id, seq, payload.result |
| Qt→设备 | error | code, message |

示例：

```json
{"msg_type":"register","device_id":"light-01","device_name":"客厅主灯","device_type":"light","room":"客厅","fw_version":"1.0.0","heartbeat_interval":5,"timestamp":1765000000,"seq":1}
{"msg_type":"command","device_id":"curtain-01","command":"set_position","params":{"position":100},"seq":1001,"timestamp":1765000032}
{"msg_type":"state","device_id":"curtain-01","timestamp":1765000033,"seq":8,"payload":{"position":40,"motion":"opening"}}
```

约定：

- **在线状态只由 heartbeat 决定**，遥测不续命；超时时间 = 3 × heartbeat_interval（默认 5 秒心跳，15 秒判定离线）。
- **command_ack 只代表“收到命令”**，界面状态以设备后续上报的 `state` 为准。
- 重复 `device_id` 注册会关闭旧连接；非法 JSON、缺字段、超长帧都会被拒绝并写入“通信日志”。

## 已实现（骨架）

- TCP 多连接接入、粘包/半包拆帧、单帧长度限制
- 设备注册与重复注册处理
- 心跳上报与超时离线判定
- 遥测/状态上报与界面刷新
- 单设备控制：灯/空调 `set_power`、窗帘 `set_position`
- 设备卡片看板 + 设备列表（Model/View）+ 通信日志
- 模拟器故障注入：断线、非法报文、暂停心跳、不应答命令

## 演示步骤

1. 启动 shiyan4（主程序），看到“监听端口 9000 · 在线 0/0”。
2. 启动模拟器并点“启动模拟”，6 张设备卡片出现。
3. 点客厅灯“开启”，日志依次出现 `[下发]` → `[应答]` → `[状态]`。
4. 点窗帘“打开”，卡片显示“打开中 40%…”直到“已打开”。
5. 勾选“暂停心跳”，等待约 15 秒，设备逐个变为离线。
6. 勾选“不应答命令”后控制设备，观察命令只有下发没有应答。
7. 点“发送非法报文”，通信日志出现“[协议错误]”。

## 下一步（按评分点推进）

1. **SQLite**：device / telemetry / command_task / event 四张表，写库放到工作线程。
2. **场景联动（核心）**：`scene` + `scene_action` 表，`SceneRunner` 状态机按顺序下发多设备命令，弹执行进度，汇总“3/4 成功”。
3. **历史与告警**：Qt Charts 曲线、阈值告警、事件列表。
4. **命令超时重试**：2 秒无 ACK 重试一次，仍失败标记超时。
5. **导出**：历史数据导出 CSV。
6. **测试与交付**：≥5 个测试用例、Release 打包、演示视频、报告。

## 注意

- 当前只监听本机 `127.0.0.1` 测试用的 9000 端口；改成局域网 ESP32 时再处理防火墙。
- 不要用 `QThread::sleep` 做场景顺序控制，用 `QTimer` + 状态机。
- 不要点击按钮后直接改界面状态，必须等设备 `state` 上报。
