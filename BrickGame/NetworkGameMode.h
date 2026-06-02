#ifndef NETWORKGAMEMODE_H
#define NETWORKGAMEMODE_H

#include "NetworkManager.h"
#include "Interpolation.h"
#include "NetworkConfig.h"
#include "raylib.h"
#include <cstdio>

/**
 * ============================================================================
 * NetworkGameMode.h - 网络游戏模式
 * ============================================================================
 * 
 * 【是什么】
 *   游戏网络功能的高层包装器。在NetworkManager基础上增加了客户端插值平滑
 *   功能，让远程对象在网络延迟下能够平滑移动而不会瞬移。
 * 
 * 【为什么】
 *   网络传输有延迟，直接使用远程对象位置会导致跳跃和抖动。通过插值平滑，
 *   在两次网络更新之间对远程对象进行平滑过渡，提升游戏体验。
 * 
 * 【怎么用】
 *   NetworkGameMode gameMode;
 *   
 *   // 启动为主机
 *   gameMode.StartAsHost(5555);
 *   
 *   // 或连接为客户端
 *   gameMode.ConnectAsClient("127.0.0.1", 5555);
 *   
 *   // 每帧更新（自动处理消息接收和插值）
 *   gameMode.Update(deltaTime);
 *   
 *   // 发送游戏状态
 *   gameMode.SendGameState(myGameState);
 *   
 *   // 获取平滑后的远程对象位置
 *   Vector2 remoteBallPos = gameMode.GetRemoteBallPosition();
 *   Vector2 remotePaddlePos = gameMode.GetRemotePaddlePosition();
 * 
 * ============================================================================
 */

#ifndef NETWORKGAMEMODE_H
#define NETWORKGAMEMODE_H

#include "NetworkManager.h"
#include "Interpolation.h"
#include "NetworkConfig.h"
#include "raylib.h"
#include <cstdio>

/**
 * 网络游戏模式 - 集成网络通信和客户端插值平滑
 * 
 * 职责：
 *   - 对NetworkManager进行包装和委托
 *   - 管理远程对象的插值平滑
 *   - 处理消息队列和游戏状态同步
 *   - 提供高层API隐藏网络细节
 * 
 * 架构：
 *   GameApp -> NetworkGameMode -> NetworkManager -> UDP Socket
 */
class NetworkGameMode {
private:
    NetworkManager networkManager;      // 底层网络管理器
    
    // 远程对象的插值平滑
    InterpolationSmoothing::InterpolatedObject remotePaddleInterp;  // 远程板的平滑
    InterpolationSmoothing::InterpolatedObject remoteBallInterp;    // 远程球的平滑
    
    // 游戏状态缓存
    GameStateMessage lastReceivedState;         // 最后接收的游戏状态
    PaddleUpdateMessage lastReceivedPaddleUpdate;  // 最后接收的板更新

public:
    /**
     * 构造函数 - 初始化网络游戏模式
     * 
     * 初始化操作：
     *   1. 创建插值平滑对象
     *   2. 设置插值速度参数
     *   3. 准备消息缓冲区
     */
    NetworkGameMode() {
        // 初始化平滑对象
        remotePaddleInterp = InterpolationSmoothing::CreatePaddleInterpolation({0, 0});
        remoteBallInterp = InterpolationSmoothing::CreateBallInterpolation({0, 0});
        remoteBallInterp.interpolationSpeed = NetworkConfig::BALL_INTERPOLATION_SPEED;
        remotePaddleInterp.interpolationSpeed = NetworkConfig::PADDLE_INTERPOLATION_SPEED;
    }
    
    /**
     * 析构函数 - 清理资源
     */
    ~NetworkGameMode() {
        Disconnect();
    }
    
    // ===== 委托到NetworkManager的方法 =====
    
    /**
     * 作为主机启动 - 委托给NetworkManager
     * @param port 监听端口
     * @return 启动是否成功
     */
    bool StartAsHost(int port = 5555) {
        return networkManager.StartAsHost(port);
    }
    
    /**
     * 作为客户端连接 - 委托给NetworkManager
     * @param hostIP 主机IP地址
     * @param port 主机端口
     * @return 连接是否成功
     */
    bool ConnectAsClient(const char* hostIP, int port = 5555) {
        return networkManager.ConnectAsClient(hostIP, port);
    }
    
    /**
     * 检查是否连接
     * @return 是否已连接
     */
    bool IsConnected() const { 
        return networkManager.IsConnected(); 
    }
    
    /**
     * 获取网络模式 - 返回当前是主机还是客户端
     * @return 网络模式（OFFLINE/HOST/CLIENT）
     */
    NetworkManager::Mode GetMode() const { 
        return networkManager.GetMode(); 
    }
    
    /**
     * 获取连接状态
     * @return 连接状态
     */
    NetworkManager::ConnectionStatus GetStatus() const { 
        return networkManager.GetStatus(); 
    }
    
    /**
     * 发送游戏状态 - 委托给NetworkManager
     * @param state 要发送的游戏状态消息
     * @return 发送是否成功
     */
    bool SendGameState(const GameStateMessage& state) {
        return networkManager.SendGameState(state);
    }
    
    /**
     * 发送板更新 - 委托给NetworkManager
     * @param update 要发送的板位置更新
     * @return 发送是否成功
     */
    bool SendPaddleUpdate(const PaddleUpdateMessage& update) {
        return networkManager.SendPaddleUpdate(update);
    }
    
    // ===== 高层功能 - 处理插值和同步 =====
    
    /**
     * 更新 - 每帧调用以处理网络通信和插值平滑
     * 
     * 流程：
     *   1. 接收所有来自网络的消息
     *   2. 处理游戏状态消息，更新远程球和板的目标位置
     *   3. 处理板更新消息（客户端发送的）
     *   4. 更新所有插值对象（使其平滑向目标位置移动）
     * 
     * @param deltaTime 上一帧的时间间隔
     */
    void Update(float deltaTime) {
        if (!IsConnected()) return;
        
        // 接收网络消息
        networkManager.ReceiveMessages();
        
        // 处理接收到的游戏状态
        GameStateMessage gameState;
        while (networkManager.GetReceivedGameState(gameState)) {
            lastReceivedState = gameState;
            
            // 更新远程球的插值目标
            remoteBallInterp.targetPos = gameState.ball.GetPosition();
            remoteBallInterp.isInterpolating = true;
            remoteBallInterp.interpolationSpeed = NetworkConfig::BALL_INTERPOLATION_SPEED;
            
            // 更新远程板的插值目标（取决于是主机还是客户端）
            if (GetMode() == NetworkManager::Mode::CLIENT) {
                remotePaddleInterp.targetPos = gameState.hostPaddle.GetPosition();
            } else {
                remotePaddleInterp.targetPos = gameState.guestPaddle.GetPosition();
            }
            remotePaddleInterp.isInterpolating = true;
            remotePaddleInterp.interpolationSpeed = NetworkConfig::PADDLE_INTERPOLATION_SPEED;
        }
        
        // 处理接收到的板更新
        PaddleUpdateMessage paddleUpdate;
        while (networkManager.GetReceivedPaddleUpdate(paddleUpdate)) {
            lastReceivedPaddleUpdate = paddleUpdate;
            remotePaddleInterp.targetPos = paddleUpdate.paddle.GetPosition();
            remotePaddleInterp.isInterpolating = true;
        }
        
        // 更新插值
        InterpolationSmoothing::UpdateInterpolation(remoteBallInterp, deltaTime);
        InterpolationSmoothing::UpdateInterpolation(remotePaddleInterp, deltaTime);
    }
    
    // 获取远程球的当前（平滑后的）位置
    const Vector2& GetRemoteBallPosition() const {
        return remoteBallInterp.currentPos;
    }
    
    // 获取远程板的当前（平滑后的）位置
    const Vector2& GetRemotePaddlePosition() const {
        return remotePaddleInterp.currentPos;
    }
    
    // 获取远程球的最后接收到的完整状态
    const GameStateMessage& GetLastReceivedGameState() const {
        return lastReceivedState;
    }
    
    // 获取远程板的最后接收到的完整状态
    const PaddleUpdateMessage& GetLastReceivedPaddleUpdate() const {
        return lastReceivedPaddleUpdate;
    }
    
    void Disconnect() {
        networkManager.Shutdown();
    }
};

#endif // NETWORKGAMEMODE_H
