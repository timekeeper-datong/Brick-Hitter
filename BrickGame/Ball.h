/**
 * ============================================================================
 * Ball.h - 球体类
 * ============================================================================
 * 
 * 【是什么】
 *   游戏中的球体对象，负责处理球的物理运动、速度管理、碰撞检测、
 *   加速逻辑和发射状态。是游戏的核心动态元素。
 * 
 * 【为什么】
 *   球是破砖游戏的核心元素，需要独立管理其物理属性（位置、速度、加速）、
 *   碰撞检测、视觉表现和游戏状态（是否发射、分值等）。
 * 
 * 【怎么用】
 *   // 创建球体
 *   Ball ball({400, 300}, {5, -5}, 8.0f, RED);
 *   
 *   // 每帧更新
 *   ball.Update();
 *   
 *   // 绘制球
 *   ball.Draw();
 *   
 *   // 检测与矩形碰撞（如板子或砖块）
 *   if (ball.BounceRect(paddle.GetRect())) {
 *       // 处理碰撞逻辑
 *   }
 *   
 *   // 发射球
 *   ball.Launch();
 * 
 * ============================================================================
 */

#ifndef BALL_H
#define BALL_H

#include "GameObject.h"

/**
 * 球体类 - 管理游戏中的球的所有行为
 * 
 * 功能：
 *   - 物理运动（位置更新、边界碰撞）
 *   - 速度管理（初速度、当前速度、加速倍数）
 *   - 碰撞检测与处理（与矩形的圆-矩形碰撞）
 *   - 发射状态管理（发射前停在板上，发射后运动）
 *   - 得分和游戏状态（分值、是否可见、加速等级）
 */
class Ball : public GameObject {
private:
    Vector2 velocity;           // 当前速度向量（每帧移动的像素数）
    Vector2 initialVelocity;    // 初始速度，用于重置
    float radius;               // 球的半径
    Color color;                // 球的颜色
    bool visible;               // 球是否可见
    int scoreValue;             // 击中该球获得的分数
    float maxSpeedMultiplier;   // 最大速度倍数（范围1.0-3.0）
    float speedFactor;          // 当前速度因子
    bool launched;              // 球是否已发射

public:
    /**
     * 构造函数 - 创建一个新的球
     * @param pos 球的初始位置（球心坐标）
     * @param vel 球的初始速度向量
     * @param r 球的半径
     * @param c 球的颜色（默认红色）
     * @param show 球是否可见（默认true）
     * @param score 击中该球获得的分数（默认10）
     */
    Ball(Vector2 pos, Vector2 vel, float r, Color c = RED, bool show = true, int score = 10)
        : GameObject(pos), velocity(vel), initialVelocity(vel), radius(r), color(c), 
          visible(show), scoreValue(score), maxSpeedMultiplier(1.0f), speedFactor(1.0f), 
          launched(false) {
    }

    /**
     * 更新 - 每帧更新球的位置和处理边界碰撞
     * 
     * 逻辑流程：
     *   1. 如果未发射，不做任何处理
     *   2. 根据速度和速度因子更新位置
     *   3. 检测左右边界碰撞，反弹
     *   4. 检测上边界碰撞，反弹
     *   5. 检测下边界（游戏失败），设为不活跃
     */
    void Update() override {
        if (!launched) {
            return;
        }

        // 根据速度和加速因子更新位置
        position.x += velocity.x * speedFactor;
        position.y += velocity.y * speedFactor;

        // 左右边界碰撞
        if (position.x - radius <= 5) {
            velocity.x = -velocity.x;
            position.x = 5 + radius;
        }
        if (position.x + radius >= GetScreenWidth() - 5) {
            velocity.x = -velocity.x;
            position.x = GetScreenWidth() - 5 - radius;
        }

        // 上边界碰撞
        if (position.y - radius <= 5) {
            velocity.y = -velocity.y;
            position.y = 5 + radius;
        }
    }

    /**
     * 绘制 - 将球渲染到屏幕上
     * 
     * 仅在可见时才绘制圆形
     */
    void Draw() override {
        if (!visible) {
            return;
        }
        DrawCircle((int)position.x, (int)position.y, radius, color);
    }

    /**
     * 矩形碰撞检测 - 检测球是否与给定矩形碰撞
     * 
     * 算法：圆与矩形的碰撞检测
     *   1. 计算圆心到矩形的最近点
     *   2. 若距离 < 半径，则发生碰撞
     *   3. 碰撞时根据碰撞方向反转速度
     *   4. 增加球的速度（加速）
     * 
     * @param rect 要检测的矩形（如板子或砖块的边界矩形）
     * @return 是否发生碰撞
     */
    bool BounceRect(const Rectangle& rect) {
        if (CheckCollisionCircleRec(position, radius, rect)) {
            // 判断碰撞方向：若碰撞点在矩形左右两侧，反转水平速度；否则反转垂直速度
            if (position.x < rect.x || position.x > rect.x + rect.width) {
                velocity.x = -velocity.x;
            }
            else {
                velocity.y = -velocity.y;
            }
            IncreaseSpeed();  // 每次碰撞加速
            return true;
        }
        return false;
    }

    /**
     * 判断超出屏幕 - 检查球是否已掉出屏幕下方（游戏失败条件）
     * @param screenHeight 屏幕高度
     * @return 球是否已掉出下方
     */
    bool IsOutOfBounds(int screenHeight) const {
        return position.y + radius >= screenHeight;
    }

    /**
     * 重置位置 - 将球移回指定位置（通常是板子中心上方）
     * @param pos 新位置
     */
    void ResetPosition(Vector2 pos) {
        position = pos;
    }

    /**
     * 重置速度 - 恢复初始速度和加速倍数
     * 通常在发射新球或关卡开始时调用
     */
    void ResetSpeed() {
        velocity = initialVelocity;
        maxSpeedMultiplier = 1.0f;
    }

    /**
     * 增加速度 - 每击中一个物体就增加速度倍数
     * 速度倍数上限为3.0倍（最高速度）
     * 每次增加0.1倍，确保速度增长不会过快
     */
    void IncreaseSpeed() {
        if (maxSpeedMultiplier < 3.0f) {
            maxSpeedMultiplier += 0.1f;
            if (maxSpeedMultiplier > 3.0f) {
                maxSpeedMultiplier = 3.0f;
            }
            // 保持速度方向，只改变大小
            velocity.x = initialVelocity.x * maxSpeedMultiplier * (velocity.x > 0 ? 1 : -1);
            velocity.y = initialVelocity.y * maxSpeedMultiplier * (velocity.y > 0 ? 1 : -1);
        }
    }

    /**
     * 获取分数值 - 获取击中该球获得的分数
     * @return 分数值
     */
    int GetScoreValue() const {
        return scoreValue;
    }

    /**
     * 设置分数值 - 改变击中该球获得的分数
     * @param value 新的分数值
     */
    void SetScoreValue(int value) {
        scoreValue = value;
    }

    /**
     * 获取速度 - 获取当前速度向量
     * @return 速度向量
     */
    Vector2 GetVelocity() const {
        return velocity;
    }

    /**
     * 设置速度 - 设置球的速度和初始速度
     * @param vel 新的速度向量
     */
    void SetVelocity(Vector2 vel) {
        velocity = vel;
        initialVelocity = vel;
    }

    /**
     * 获取半径 - 获取球的半径
     * @return 球的半径
     */
    float GetRadius() const {
        return radius;
    }

    /**
     * 设置颜色 - 改变球的显示颜色
     * @param c 新颜色
     */
    void SetColor(Color c) {
        color = c;
    }

    /**
     * 设置速度因子 - 设置当前的速度倍数因子
     * @param factor 速度因子（1.0 = 正常速度，2.0 = 2倍速度等）
     */
    void SetSpeedFactor(float factor) {
        speedFactor = factor;
    }

    /**
     * 获取发射状态 - 检查球是否已发射
     * @return 球是否已发射
     */
    bool IsLaunched() const {
        return launched;
    }

    /**
     * 发射球 - 让球开始运动
     * 通常在玩家按下空格键时调用
     */
    void Launch() {
        launched = true;
    }

    /**
     * 重置发射状态 - 将球设为未发射状态
     * 让球停在板子上，等待下一次发射
     */
    void ResetLaunchState() {
        launched = false;
    }
};

#endif