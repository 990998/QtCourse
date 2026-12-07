# 智能家居设备管理与场景联动（课程设计骨架）

对应 2026 秋季《Qt 应用程序开发》课程设计题库 **第 1 题**。

当前版本已完成：设备接入、心跳与状态同步、单设备控制、**场景联动**（SQLite + `SceneRunner` + 执行进度），以及**历史曲线与阈值告警**（遥测落库、Qt Charts、告警事件列表）。

测试用例见 `docs/测试用例.md`；Release 打包和报告是下一步工作，见文末清单。

## 目录结构

```
shiyan4/
├── shiyan4/                   Qt 主程序（Qt Creator 工程，监控端）
│   ├── shiyan4.pro
│   ├── core/                  协议、设备注册表、心跳超时、场景状态机、告警规则
│   ├── data/                  SQLite（场景 / 遥测 / 告警 / 执行记录）
│   ├── net/                   QTcpServer / 每连接 Session
│   ├── model/                 设备表 Model（QAbstractTableModel）
│   └── ui/                    主窗口、设备卡片、场景页、执行进度窗口
├── DeviceSimulator/           独立模拟器（6 台虚拟设备）
├── docs/测试用例.md           测试用例与复现命令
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
DeviceSimulator.exe --auto --alarm        :: 让两个温湿度传感器上报超限数据
DeviceSimulator.exe --auto --suspend curtain-01 :: 让窗帘设备离线（场景部分失败）

shiyan4.exe --auto-scene 1                :: 启动 8 秒后自动执行“回家”，用于测试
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

## 场景联动与数据库

SQLite 文件在 exe 同目录：`smarthome.db`，首次运行自动建表并写入三个场景。

主要表：

| 表 | 用途 |
|---|---|
| scene | 场景（回家/离家/睡眠） |
| scene_action | 场景动作：设备、命令、参数、延迟、顺序 |
| scene_run | 每次执行的开始/结束时间、状态、汇总 |
| command_task | 每条下发命令的 seq、应答状态、重试次数、错误 |

内置场景：

| 场景 | 动作 |
|---|---|
| 回家 | 客厅灯开 → 窗帘 100% → 空调制冷 26℃ |
| 离家 | 客厅灯关 → 卧室灯关 → 空调关 → 窗帘 0% |
| 睡眠 | 客厅灯关 → 卧室灯开 → 亮度 10% → 空调 27℃ |

执行规则：

- 按 `sort` 顺序执行，动作之间按 `delay_ms` 间隔。
- 下发后 2.5 秒无 `command_ack` → 重试一次；再超时标记失败。
- 收到 ACK 后等设备 `state` 上报，3 秒内收到才算“执行成功”；只应答无状态按成功并提示。
- 设备离线或设备返回 `result != ok` 直接标记失败。
- 结束后写入 `scene_run.summary`，例如 `回家：2/3 成功，失败：curtain-01`。

## 历史曲线与阈值告警

- 传感器每 2 秒上报一次温湿度，主程序写入 `telemetry` 表（device_id / metric / value / ts）。
- “历史与告警”页：选设备、指标（温度/湿度）、时间范围（5 分钟 / 30 分钟 / 2 小时 / 全部），Qt Charts 绘制曲线，默认每 5 秒自动刷新。
- 阈值规则：

| 指标 | 告警阈值 | 恢复阈值 | 说明 |
|---|---|---|---|
| temperature | > 30 ℃ | < 29.5 ℃ | 越过阈值记一条告警，恢复后记一条恢复事件 |
| humidity | > 75 % | < 74 % | 同上 |

- 只在“正常 → 超限”和“超限 → 正常”的跳变时写事件，不会每 2 秒重复刷屏。
- 告警写入 `event` 表；看板顶部出现红色告警条，标签页标题显示当前告警数；事件列表可选中后“确认”。
- 模拟器新增“模拟温湿度超限”开关（或 `--alarm`），勾上后两个传感器上报约 32℃ / 78%，取消后恢复 25.5℃ / 55%。

## 已实现

- TCP 多连接接入、粘包/半包拆帧、单帧长度限制
- 设备注册与重复注册处理
- 心跳上报与超时离线判定
- 遥测/状态上报与界面刷新
- 单设备控制：灯/空调 `set_power`、窗帘 `set_position`
- 设备卡片看板 + 设备列表（Model/View）+ 通信日志
- SQLite 场景表、执行记录、命令任务记录
- 场景联动：顺序下发、ACK/状态双确认、超时重试、执行进度窗口、失败汇总
- 遥测落库与 Qt Charts 历史曲线（设备/指标/时间范围筛选、自动刷新）
- 阈值告警：跳变检测、告警/恢复事件、看板红色告警条、事件确认
- CSV 导出：当前曲线数据、告警事件（UTF-8 BOM，Excel 打开中文正常）
- 模拟器故障注入：断线、非法报文、暂停心跳、不应答命令、温湿度超限、单台设备离线

## 演示步骤

1. 启动 shiyan4（主程序），看到“监听端口 9000 · 在线 0/0”。
2. 启动模拟器并点“启动模拟”，6 张设备卡片出现。
3. 点客厅灯“开启”，日志依次出现 `[下发]` → `[应答]` → `[状态]`。
4. 点窗帘“打开”，卡片显示“打开中 40%…”直到“已打开”。
5. 勾选“暂停心跳”，等待约 15 秒，设备逐个变为离线。
6. 勾选“不应答命令”后控制设备，观察命令只有下发没有应答。
7. 点“发送非法报文”，通信日志出现“[协议错误]”。
8. 切到“场景联动”，点“回家”，进度窗口逐条显示：下发中 → 已应答 → 成功。
9. 在模拟器设备表选中 `curtain-01` → 点“选中离线”，再执行“回家”，汇总显示 `2/3 成功，失败：curtain-01`。
10. 勾选模拟器的“模拟温湿度超限”，看板顶部出现红色告警条，标签页显示 `历史与告警 (4)`。
11. 切到“历史与告警”，看温度/湿度曲线冲高；事件列表出现 4 条告警。
12. 取消“模拟温湿度超限”，几秒后出现 4 条恢复事件，告警条消失。
13. 用 DB Browser for SQLite 打开 `smarthome.db`，查看 `telemetry`、`event`、`scene_run`、`command_task`。
14. 在历史页点“导出曲线 CSV” / “导出告警 CSV”，用 Excel 打开检查中文和列对齐。

## 下一步（按评分点推进）

1. **持久化完善**：device / event 写入工作线程，遥测表加保留策略。
2. **测试截图**：按 `docs/测试用例.md` 补齐 T02/T03/T04/T06/T13/T14/T15 的截图。
3. **交付**：Release 打包、演示视频、报告、Git 提交记录。

## 部署（Release 交付）

先编译 Release，再对 exe 运行 windeployqt（会带上 Qt5Sql 和 `sqldrivers/qsqlite.dll`）：

```bat
E:\Qt\5.12.11\mingw73_64\bin\windeployqt.exe --release --compiler-runtime ^
    shiyan4\build\release\shiyan4.exe
```

然后把整个 `release` 目录打包。`smarthome.db` 可以一并提交（含场景和演示记录），也可以删掉让程序首次运行时重新生成。

## 注意

- 当前只监听本机 `127.0.0.1` 测试用的 9000 端口；改成局域网 ESP32 时再处理防火墙。
- 不要用 `QThread::sleep` 做场景顺序控制，用 `QTimer` + 状态机。
- 不要点击按钮后直接改界面状态，必须等设备 `state` 上报。
