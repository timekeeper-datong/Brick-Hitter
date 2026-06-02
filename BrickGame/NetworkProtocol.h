/**
 * ============================================================================
 * NetworkProtocol.h - 网络协议定义
 * ============================================================================
 * 
 * 【是什么】
 *   定义游戏网络通信中使用的所有消息类型和数据结构。这是主机和客户端之间
 *   通信的约定，确保双方理解彼此发送的数据。
 * 
 * 【为什么】
 *   网络通信需要统一的数据格式。通过定义明确的消息结构，确保：
 *   1. 数据在网络上被正确序列化和反序列化
 *   2. 主机和客户端理解彼此的消息
 *   3. 易于扩展新的消息类型
 *   4. 便于调试和维护
 * 
 * 【怎么用】
 *   // 创建游戏状态消息
 *   GameStateMessage state;
 *   state.timestamp = (uint32_t)GetTime();
 *   state.ball.FromVector2(ballPos, ballVel, ballRadius);
 *   state.hostScore = 100;
 *   
 *   // 通过网络发送（NetworkManager会处理）
 *   networkManager.SendGameState(state);
 *   
 *   // 接收方会得到同样的数据结构
 *   GameStateMessage receivedState;
 *   networkManager.GetReceivedGameState(receivedState);
 * 
 * ============================================================================
 */

#ifndef NETWORKPROTOCOL_H
#define NETWORKPROTOCOL_H

#include "raylib.h"
#include <cstring>
#include <cstdint>

// 网络消息大小限制
constexpr int MAX_SYNC_BRICKS = 96;      // 最多同步96个砖块状态
constexpr int MAX_SYNC_POWERUPS = 24;    // 最多同步24个道具

/**
 * 消息类型枚举 - 定义所有可能的网络消息类型
 * 
 * 每种消息类型代表不同的游戏事件或信息：
 *   HELLO - 两端连接时的握手消息
 *   GAME_STATE - 主机定期发送的完整游戏状态
 *   PADDLE_UPDATE - 客户端发送的板位置更新
 *   GAME_START - 游戏开始信号
 *   GAME_OVER - 游戏结束信号
 *   SCORE_UPDATE - 分数和生命值更新
 */
// 网络消息类型
enum class MessageType : uint8_t {
    HELLO = 1,              // 握手消息
    GAME_STATE = 2,         // 游戏状态（球、板位置）
    PADDLE_UPDATE = 3,      // 板位置更新
    GAME_START = 4,         // 游戏开始
    GAME_OVER = 5,          // 游戏结束
    SCORE_UPDATE = 6        // 分数更新
};

/**
 * 网络消息基类 - 所有消息的基础结构
 * 
 * 包含所有消息都需要的通用字段：
 *   - type：消息类型
 *   - timestamp：消息发送时的时间戳
 */
// 网络消息基类
struct NetworkMessage {
    MessageType type;       // 消息类型
    uint32_t timestamp;     // 时间戳（用于消息同步和顺序检验）
    
    /**
     * 构造函数
     * @param t 消息类型
     */
    NetworkMessage(MessageType t = MessageType::HELLO) 
        : type(t), timestamp(0) {}
    
    /**
     * 获取消息大小 - 用于序列化和网络传输
     * @return 消息在网络上占用的字节数
     */
    virtual size_t GetSize() const {
        return sizeof(MessageType) + sizeof(uint32_t);
    }
};

/**
 * 握手消息 - 连接时进行的握手通信
 * 
 * 用途：
 *   1. 主机监听，客户端发送第一条HELLO
 *   2. 主机验证并响应HELLO
 *   3. 确立连接
 * 
 * 字段：
 *   - isHost：发送方是否是主机
 *   - playerName：玩家昵称（用于识别）
 */
// 握手消息
struct HelloMessage : public NetworkMessage {
    bool isHost;                    // 发送方是否是主机
    char playerName[32];            // 玩家昵称
    
    /**
     * 构造函数 - 初始化握手消息
     */
    HelloMessage() : NetworkMessage(MessageType::HELLO), isHost(false) {
        memset(playerName, 0, sizeof(playerName));
    }
    
    /**
     * 获取消息大小
     * @return 握手消息的总大小
     */
    size_t GetSize() const override {
        return sizeof(MessageType) + sizeof(uint32_t) + sizeof(bool) + sizeof(playerName);
    }
};

/**
 * 球状态数据 - 网络上传输的球信息
 * 
 * 包含：
 *   - 位置 (posX, posY)
 *   - 速度 (velX, velY)
 *   - 半径和可见性
 * 
 * 注意：使用float而不是Vector2是为了确保跨平台的二进制兼容性
 */
// 球状态信息
struct BallStateData {
    float posX;             // 球的X坐标
    float posY;             // 球的Y坐标
    float velX;             // 球的X速度
    float velY;             // 球的Y速度
    float radius;           // 球的半径
    bool visible;           // 球是否可见
    
    BallStateData() : posX(0), posY(0), velX(0), velY(0), radius(10), visible(true) {}
    
    void FromVector2(Vector2 pos, Vector2 vel, float r) {
        posX = pos.x;
        posY = pos.y;
        velX = vel.x;
        velY = vel.y;
        radius = r;
    }
    
    Vector2 GetPosition() const {
        return { posX, posY };
    }
    
    Vector2 GetVelocity() const {
        return { velX, velY };
    }
};

// 板状态信息
struct PaddleStateData {
    float posX;
    float posY;
    float width;
    float height;
    
    PaddleStateData() : posX(0), posY(0), width(100), height(20) {}
    
    void FromGameObject(Vector2 pos, float w, float h) {
        posX = pos.x;
        posY = pos.y;
        width = w;
        height = h;
    }
    
    Vector2 GetPosition() const {
        return { posX, posY };
    }
};

struct PowerUpStateData {
    float posX;
    float posY;
    uint8_t type;
    uint8_t active;

    PowerUpStateData() : posX(0), posY(0), type(0), active(0) {}
};

// 游戏状态消息（主机发送）
struct GameStateMessage : public NetworkMessage {
    BallStateData ball;
    PaddleStateData hostPaddle;
    PaddleStateData guestPaddle;
    int hostScore;
    int guestScore;
    int hostLives;
    int guestLives;
    int brickCount;
    uint8_t brickActive[MAX_SYNC_BRICKS];
    int powerUpCount;
    PowerUpStateData powerUps[MAX_SYNC_POWERUPS];
    uint8_t widePaddleActive;
    uint8_t frenzyActive;
    
    GameStateMessage() 
        : NetworkMessage(MessageType::GAME_STATE),
                    hostScore(0), guestScore(0), hostLives(3), guestLives(3),
                    brickCount(0), powerUpCount(0), widePaddleActive(0), frenzyActive(0) {
                memset(brickActive, 0, sizeof(brickActive));
        for (int i = 0; i < MAX_SYNC_POWERUPS; ++i) {
            powerUps[i] = PowerUpStateData();
        }
        }
    
    size_t GetSize() const override {
        return sizeof(MessageType) + sizeof(uint32_t) + 
               sizeof(BallStateData) + sizeof(PaddleStateData) * 2 +
               sizeof(int) * 6 +
               sizeof(brickActive) +
               sizeof(powerUps) +
               sizeof(uint8_t) * 2;
    }
};

// 板位置更新消息（客户端发送）
struct PaddleUpdateMessage : public NetworkMessage {
    PaddleStateData paddle;
    
    PaddleUpdateMessage() : NetworkMessage(MessageType::PADDLE_UPDATE) {}
    
    size_t GetSize() const override {
        return sizeof(MessageType) + sizeof(uint32_t) + sizeof(PaddleStateData);
    }
};

// 游戏开始消息
struct GameStartMessage : public NetworkMessage {
    int difficulty;  // 0=Easy, 1=Normal, 2=Hard
    bool isHost;
    
    GameStartMessage() 
        : NetworkMessage(MessageType::GAME_START), difficulty(1), isHost(true) {}
    
    size_t GetSize() const override {
        return sizeof(MessageType) + sizeof(uint32_t) + sizeof(int) + sizeof(bool);
    }
};

// 分数更新消息
struct ScoreUpdateMessage : public NetworkMessage {
    int hostScore;
    int guestScore;
    int hostLives;
    int guestLives;
    
    ScoreUpdateMessage() 
        : NetworkMessage(MessageType::SCORE_UPDATE),
          hostScore(0), guestScore(0), hostLives(3), guestLives(3) {}
    
    size_t GetSize() const override {
        return sizeof(MessageType) + sizeof(uint32_t) + sizeof(int) * 4;
    }
};

#endif // NETWORKPROTOCOL_H
