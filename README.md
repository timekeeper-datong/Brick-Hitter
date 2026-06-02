# 🧱 BrickGame - 网络多人砖块消消乐游戏

**一款支持本地网络双人对战的经典砖块消消乐游戏**

![Language](https://img.shields.io/badge/Language-C%2B%2B17-blue)
![Platform](https://img.shields.io/badge/Platform-Windows-brightgreen)
![License](https://img.shields.io/badge/License-MIT-green)

---

## 📋 项目简介

BrickGame是一款经典的砖块消除游戏，融合了现代网络技术，支持局域网双人实时对战。玩家控制板子击打球体，消除顶部的砖块。游戏支持单机模式和网络双人模式，具有流畅的物理引擎和实时网络同步。

### 🎮 游戏特点

- **经典玩法**：简单易学，高度易上瘾
- **物理引擎**：真实的碰撞检测和反弹效果
- **网络对战**：支持局域网双人实时同步
- **平滑渲染**：基于raylib的高性能图形渲染
- **高度可配置**：易于调整难度、规则和网络参数

---

## 🏗️ 项目结构

```
BrickGame/
├── src/                    # 源代码
│   ├── main.cpp           # 单机模式主入口
│   ├── main_network.cpp   # 网络菜单模式主入口
│   ├── main_network_demo.cpp # 网络演示模式主入口
│   ├── Ball.cpp           # 球体类实现
│   ├── Paddle.cpp         # 板子类实现
│   └── Brick.cpp          # 砖块类实现
├── include/               # 头文件
│   ├── GameObject.h       # 游戏对象基类
│   ├── Ball.h             # 球体类
│   ├── Paddle.h           # 板子类
│   ├── Brick.h            # 砖块类
│   ├── GameApp.h          # 游戏应用主类
│   ├── NetworkProtocol.h  # 网络协议定义
│   ├── NetworkManager.h   # 网络管理器
│   ├── NetworkGameMode.h  # 网络游戏模式
│   ├── NetworkGameApp.h   # 网络游戏应用
│   ├── Interpolation.h    # 客户端插值平滑
│   ├── NetworkConfig.h    # 网络配置
│   ├── PhysicalObject.h   # 物理对象接口
│   ├── VisualObject.h     # 可视对象接口
│   └── PowerUp.h          # 道具类
├── build/                 # 编译产物（已添加到.gitignore）
│   └── *.exe
├── CMakeLists.txt         # CMake构建配置
├── .vscode/
│   └── tasks.json         # VS Code编译任务
└── README.md             # 项目文档（本文件）
```

---

## 🚀 编译运行步骤

### 前置要求

- **操作系统**：Windows 10/11
- **编译器**：MinGW-w64 (推荐 GCC 9.0+)
- **依赖库**：Raylib 5.5+
- **网络库**：Winsock2 (Windows内置)
- **C++标准**：C++17

### 方式一：使用VS Code任务（推荐）

1. **打开项目**：在VS Code中打开项目文件夹

2. **编译单机版本**：
   ```
   Ctrl+Shift+B → 选择 "Build BrickGame (raylib)"
   ```

3. **编译网络演示版本**：
   ```
   Ctrl+Shift+B → 选择 "Build BrickGame Network Demo"
   ```

4. **运行游戏**：
   ```
   Ctrl+Shift+B → 选择相应的 "Run" 任务
   ```

### 方式二：手动编译

#### 编译单机版本
```bash
cd BrickGame
g++ -std=c++17 -g -Wall -Wextra \
  -I"C:\raylib-5.5\raylib-5.5_win64_mingw-w64\include" \
  main.cpp Ball.cpp Paddle.cpp Brick.cpp \
  -L"C:\raylib-5.5\raylib-5.5_win64_mingw-w64\lib" \
  -lraylib -lopengl32 -lgdi32 -lwinmm \
  -o build\BrickGame.exe
```

#### 编译网络演示版本
```bash
cd BrickGame
g++ -std=c++17 -g -Wall -Wextra \
  -I"C:\raylib-5.5\raylib-5.5_win64_mingw-w64\include" \
  main_network_demo.cpp Ball.cpp Paddle.cpp Brick.cpp \
  -L"C:\raylib-5.5\raylib-5.5_win64_mingw-w64\lib" \
  -lraylib -lopengl32 -lgdi32 -lwinmm -lws2_32 \
  -o build\BrickGameDemo.exe
```

### 方式三：运行已编译的可执行文件

```bash
# 单机版本
./BrickGame/build/BrickGame.exe

# 网络演示版本（主机模式）
./BrickGame/build/BrickGameDemo.exe --host

# 网络演示版本（客户端模式，连接到本地主机）
./BrickGame/build/BrickGameDemo.exe --client 127.0.0.1

# 网络演示版本（客户端模式，连接到远程主机）
./BrickGame/build/BrickGameDemo.exe --client <HOST_IP>
```

---

## 🎮 操作说明

### 单机模式操作

| 操作 | 按键 |
|------|------|
| **移动板子** | 鼠标移动 |
| **发射球** | 空格键 |
| **暂停/继续** | P 键 |
| **返回菜单** | ESC 键 |
| **退出游戏** | 关闭窗口 |

### 网络模式操作

**主机端**：
1. 运行程序选择"作为主机启动"或使用 `--host` 参数
2. 等待客户端连接（界面会显示 "等待客户端连接..." ）
3. 客户端连接后，使用鼠标控制板子，空格键发射球

**客户端端**：
1. 运行程序选择"连接到主机"或使用 `--client <HOST_IP>` 参数
2. 输入主机IP地址（本地网络使用 127.0.0.1）
3. 连接成功后，使用鼠标控制板子
4. 同步接收主机的球和对方板的位置

### 游戏规则

- **目标**：消除所有砖块以通过关卡
- **得分**：击中砖块获得分数（普通砖块10分，金色砖块50分）
- **生命值**：初始3条命，球掉出屏幕下方扣除1条命
- **失败**：生命值降为0时游戏结束
- **加速**：每击中砖块一次，球速增加10%（最高3倍速）

---

## ✨ 功能列表

### ✅ 已实现功能

#### 核心游戏功能
- [x] 球体物理模型（重力、碰撞、反弹）
- [x] 板子控制（鼠标跟踪、边界限制）
- [x] 砖块消除（碰撞检测、动态消除）
- [x] 得分系统（普通砖块+金色砖块）
- [x] 生命值管理（初始3条命）
- [x] 关卡系统（多个难度级别）
- [x] 游戏状态管理（菜单、运行、暂停、游戏结束）

#### 网络功能
- [x] UDP网络通信基础设施
- [x] 主机/客户端架构
- [x] 实时状态同步（球、板位置、分数）
- [x] 客户端插值平滑（消除网络延迟抖动）
- [x] 握手和连接管理
- [x] 消息队列系统
- [x] 网络配置参数化

#### 图形和输入
- [x] 基于Raylib的2D图形渲染
- [x] 鼠标输入处理
- [x] 键盘事件响应
- [x] 帧率控制（60 FPS）
- [x] 文字和UI渲染

### 🔄 进行中的功能

- [ ] 更多关卡设计（关卡编辑器）
- [ ] 道具系统（加速、减速、扩大板子等）
- [ ] 音效和背景音乐
- [ ] 高分排行榜（本地保存）

### 📋 计划中的功能

- [ ] 4人网络对战
- [ ] TCP可靠传输模式
- [ ] 消息加密
- [ ] 互联网游戏（非局域网）
- [ ] 延迟补偿算法
- [ ] 重玩功能（本地录像回放）
- [ ] 手柄支持

---

## 🌐 网络模式详解

### 网络架构

```
┌─────────────────────────┐         ┌─────────────────────────┐
│    主机端               │◄──UDP──►│    客户端               │
│  (Host/Server)          │         │  (Client)               │
│                         │         │                         │
│ • 球物理计算            │         │ • 控制本地板            │
│ • 主状态管理            │         │ • 接收远程球/板         │
│ • 发送GAME_STATE        │         │ • 插值平滑              │
│ • 接收PADDLE_UPDATE     │         │ • 发送PADDLE_UPDATE     │
└─────────────────────────┘         └─────────────────────────┘
```

### 消息协议

| 消息类型 | 发送方 | 内容 | 频率 |
|---------|-------|------|------|
| HELLO | 两端 | 握手确认 | 连接时 |
| GAME_STATE | 主机 | 球位置/速度、主机板位置、分数、生命 | 30 Hz |
| PADDLE_UPDATE | 客户端 | 客户端板位置 | 60 Hz |
| SCORE_UPDATE | 主机 | 当前分数和生命值 | 事件触发 |
| GAME_START | 主机 | 游戏难度和参数 | 游戏开始 |
| GAME_OVER | 主机 | 游戏结束信息 | 游戏结束 |

### 网络配置参数

在 `NetworkConfig.h` 中可配置：

```cpp
constexpr uint16_t DEFAULT_PORT = 5555;              // UDP端口号
constexpr float STATE_UPDATE_RATE = 30.0f;           // 状态更新频率(Hz)
constexpr float PADDLE_UPDATE_RATE = 60.0f;          // 板更新频率(Hz)
constexpr float BALL_INTERPOLATION_SPEED = 0.2f;     // 球平滑速度
constexpr float PADDLE_INTERPOLATION_SPEED = 0.25f;  // 板平滑速度
constexpr float CONNECTION_TIMEOUT = 5.0f;           // 连接超时(秒)
```

### 平滑插值算法

客户端使用smoothstep缓动函数平滑远程对象位置，避免网络延迟导致的瞬移：

```
接收新位置 → 设置目标位置 → 逐帧插值 → 当前位置平滑过渡到目标位置
```

---

## 🔧 API 使用示例

### 单机游戏
```cpp
#include "GameApp.h"

int main() {
    GameApp app;
    return app.Run();
}
```

### 网络游戏（主机端）
```cpp
#include "NetworkGameApp.h"

NetworkGameApp game;
game.StartAsHost(5555);  // 启动主机，监听5555端口

while (game.IsRunning()) {
    game.Update(GetFrameTime());
    game.Draw();
}
```

### 网络游戏（客户端）
```cpp
#include "NetworkGameApp.h"

NetworkGameApp game;
game.ConnectAsClient("192.168.1.100", 5555);  // 连接到主机

while (game.IsRunning()) {
    game.Update(GetFrameTime());
    game.Draw();
}
```

---

## 📊 性能指标

| 指标 | 数值 |
|------|------|
| **帧率** | 60 FPS |
| **网络延迟** | < 100ms（本地网络） |
| **带宽消耗** | ~2KB/s |
| **内存占用** | ~50MB |
| **CPU占用** | ~5-15%（取决于砖块数量） |
| **支持最大砖块数** | 1000+ |

---

## 🐛 故障排除

### 编译问题

**问题**：编译错误 "undefined reference to `WSAStartup'"
```
解决：确保使用 -lws2_32 标志链接 Windows Sockets 库
```

**问题**：找不到 raylib 头文件
```
解决：检查 -I 路径是否正确指向 raylib include 目录
```

### 运行问题

**问题**：网络版本无法连接
```
解决：
1. 确保防火墙允许 UDP 5555 端口
2. 检查主机IP是否正确
3. 尝试使用 127.0.0.1（本地测试）
4. 检查网络连接状态
```

**问题**：网络同步不稳定
```
解决：
1. 检查网络延迟是否过高（> 500ms）
2. 调整 NetworkConfig.h 中的平滑参数
3. 减少其他网络流量
```

**问题**：游戏闪退或崩溃
```
解决：
1. 检查 raylib 版本是否为 5.5+
2. 查看控制台输出获取错误信息
3. 尝试重新编译
```

---

## 🤝 贡献指南

欢迎提交 Issue 和 Pull Request！

### 开发流程

1. Fork 项目
2. 创建特性分支 (`git checkout -b feature/amazing-feature`)
3. 提交更改 (`git commit -m 'Add amazing feature'`)
4. 推送到分支 (`git push origin feature/amazing-feature`)
5. 开启 Pull Request

---

## 📝 代码规范

### 命名约定
- **类名**：PascalCase (例：`BrickGame`, `NetworkManager`)
- **函数名**：camelCase (例：`Update()`, `CheckCollision()`)
- **变量名**：camelCase (例：`ballPosition`, `isActive`)
- **常量**：UPPER_SNAKE_CASE (例：`MAX_SPEED`, `DEFAULT_PORT`)

### 注释规范
每个公共类和关键函数应包含：
- **是什么**：功能描述
- **为什么**：实现目的
- **怎么用**：使用示例

例如：
```cpp
/**
 * 球体类 - 处理球的物理运动、碰撞和渲染
 * 
 * 为什么存在：游戏的核心元素，需要处理重力、速度、碰撞检测
 * 
 * 怎么用：
 *   Ball ball({400, 300}, {5, -5}, 8.0f, RED);
 *   ball.Update();
 *   ball.Draw();
 */
class Ball : public GameObject { ... };
```

---

## 📚 相关文档

- [网络功能详细文档](./NETWORK_README.md) - 详细的网络实现细节
- [实现总结](./IMPLEMENTATION_SUMMARY.md) - 项目完成状态总结

---

## 📄 许可证

本项目采用 MIT 许可证。详见 [LICENSE](./LICENSE) 文件。

---

## 👥 作者

**开发团队**
- 项目架构与核心游戏逻辑
- 网络功能集成
- 文档编写

---

## 🎯 快速开始

```bash
# 1. 克隆项目
git clone https://github.com/yourusername/BrickGame.git
cd BrickGame

# 2. 编译（VS Code 中按 Ctrl+Shift+B）
# 或手动编译命令见上文

# 3. 运行单机版本
./BrickGame/build/BrickGame.exe

# 4. 运行网络版本（主机端）
./BrickGame/build/BrickGameDemo.exe --host

# 5. 运行网络版本（客户端，另开一个终端）
./BrickGame/build/BrickGameDemo.exe --client 127.0.0.1
```

---

## 💡 常见问题 (FAQ)

**Q: 支持单机和网络双人吗？**
A: 是的，项目同时支持单机模式和本地网络双人模式。

**Q: 支持超过2个玩家吗？**
A: 当前只支持2个玩家。多人模式在计划中。

**Q: 支持互联网游戏吗？**
A: 目前仅支持局域网。互联网支持在规划中。

**Q: 如何修改游戏难度？**
A: 在 GameApp.h 中调整 BRICK_ROWS、BRICK_COLS 和初始球速。

**Q: 如何添加新关卡？**
A: 编辑 GameApp::InitializeLevel() 方法，修改砖块布局和参数。

---

## 📞 联系方式

- 提交 Issue：[GitHub Issues](https://github.com/yourusername/BrickGame/issues)
- 讨论：[GitHub Discussions](https://github.com/yourusername/BrickGame/discussions)

---

**最后更新**：2026年6月  
**版本**：1.0.0

