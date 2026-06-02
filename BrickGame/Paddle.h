/**
 * ============================================================================
 * Paddle.h - 板子类
 * ============================================================================
 * 
 * 【是什么】
 *   玩家控制的板子对象，负责控制球的反弹。可以通过鼠标或键盘控制左右移动，
 *   是玩家与游戏的主要交互方式。
 * 
 * 【为什么】
 *   板子是破砖游戏中玩家控制的唯一对象，需要管理其位置、控制状态、
 *   边界限制和与球的碰撞。
 * 
 * 【怎么用】
 *   // 创建板子
 *   Paddle paddle(300.0f, 550.0f, 100.0f, 15.0f, BLUE);
 *   
 *   // 每帧更新（鼠标跟踪）
 *   paddle.Update();
 *   
 *   // 绘制板子
 *   paddle.Draw();
 *   
 *   // 设置板子边界
 *   paddle.SetBounds(0.0f, 800.0f);
 *   
 *   // 改变板子宽度（如通过道具）
 *   paddle.SetWidth(150.0f);
 *   
 *   // 检测与球的碰撞
 *   if (ball.BounceRect(paddle.GetRect())) {
 *       // 碰撞处理
 *   }
 * 
 * ============================================================================
 */

#ifndef PADDLE_H
#define PADDLE_H

#include "GameObject.h"

/**
 * 板子类 - 管理玩家控制的板子
 * 
 * 功能：
 *   - 鼠标或键盘控制移动
 *   - 边界限制（不能超出屏幕边界）
 *   - 宽度调整（可通过道具改变大小）
 *   - 与球的碰撞检测（通过GetRect方法）
 *   - 控制启用/禁用
 */
class Paddle : public GameObject {
private:
    float width;               // 板子的宽度
    float height;              // 板子的高度
    Color color;               // 板子的颜色
    bool useMouseControl;      // 是否使用鼠标控制（否则禁用）
    float minBoundX;           // 板子可以移动的最左边界
    float maxBoundX;           // 板子可以移动的最右边界

    /**
     * 限制位置到边界内 - 私有方法
     * 确保板子始终在指定的边界内，不会超出屏幕
     * 计算：
     *   - 右边界 = maxBoundX - width（确保板子右侧不超过maxBoundX）
     *   - 如果左侧位置 < minBoundX，移到 minBoundX
     *   - 如果左侧位置 > 右边界，移到右边界
     */
    void ClampToBounds() {
        float rightLimit = maxBoundX - width;
        if (rightLimit < minBoundX) {
            rightLimit = minBoundX;
        }
        if (position.x < minBoundX) {
            position.x = minBoundX;
        }
        if (position.x > rightLimit) {
            position.x = rightLimit;
        }
    }

public:
    /**
     * 构造函数 - 创建一个新的板子
     * @param x 板子的初始X坐标
     * @param y 板子的初始Y坐标（通常在屏幕下方）
     * @param w 板子的宽度
     * @param h 板子的高度
     * @param c 板子的颜色（默认蓝色）
     */
    Paddle(float x, float y, float w, float h, Color c = BLUE)
        : GameObject({ x, y }), width(w), height(h), color(c), useMouseControl(true), 
          minBoundX(0.0f), maxBoundX((float)GetScreenWidth()) {
        if (maxBoundX <= minBoundX) {
            maxBoundX = 800.0f;  // 默认屏幕宽度
        }
        ClampToBounds();
    }

    /**
     * 更新 - 每帧跟踪鼠标位置
     * 
     * 逻辑：
     *   1. 如果鼠标控制已禁用，不做任何处理
     *   2. 获取鼠标X坐标，设置为板子的中心
     *   3. 限制位置到边界内
     */
    void Update() override {
        if (!useMouseControl) {
            return;
        }
        position.x = (float)GetMouseX() - width / 2.0f;
        ClampToBounds();
    }

    /**
     * 绘制 - 将板子渲染到屏幕上
     */
    void Draw() override {
        DrawRectangleRec(GetRect(), color);
    }

    /**
     * 获取矩形 - 获取板子的边界矩形（用于碰撞检测）
     * @return 板子的矩形区域
     */
    Rectangle GetRect() const {
        return { position.x, position.y, width, height };
    }

    /**
     * 获取宽度 - 获取板子当前的宽度
     * @return 板子宽度
     */
    float GetWidth() const {
        return width;
    }

    /**
     * 设置宽度 - 改变板子的宽度（通常通过道具）
     * 
     * 算法：
     *   1. 计算当前板子的中心X坐标
     *   2. 更新宽度
     *   3. 重新计算左边界位置，使得中心保持不变
     *   4. 限制位置到边界内
     * 
     * @param newWidth 新的宽度
     */
    void SetWidth(float newWidth) {
        float centerX = position.x + width / 2.0f;
        width = newWidth;
        position.x = centerX - width / 2.0f;
        ClampToBounds();
    }

    /**
     * 设置鼠标控制 - 启用或禁用鼠标控制
     * @param enabled 是否启用鼠标控制
     */
    void SetControlEnabled(bool enabled) {
        useMouseControl = enabled;
    }

    /**
     * 设置边界 - 设置板子可以移动的左右边界
     * 
     * @param minX 左边界
     * @param maxX 右边界
     */
    void SetBounds(float minX, float maxX) {
        minBoundX = minX;
        maxBoundX = maxX;
        if (maxBoundX <= minBoundX) {
            maxBoundX = minBoundX + width + 1.0f;
        }
        ClampToBounds();
    }

    /**
     * 获取中心X坐标 - 获取板子中心在X轴上的位置
     * @return 板子中心的X坐标
     */
    float GetCenterX() const {
        return position.x + width / 2.0f;
    }

    /**
     * 设置中心X坐标 - 根据中心X坐标设置板子位置
     * 
     * 算法：
     *   1. 根据中心坐标计算左边界位置
     *   2. 限制位置到边界内
     * 
     * @param cx 板子中心应该位于的X坐标
     */
    void SetCenterX(float cx) {
        position.x = cx - width / 2.0f;
        ClampToBounds();
    }
};

#endif