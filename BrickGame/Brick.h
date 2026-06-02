/**
 * ============================================================================
 * Brick.h - 砖块类
 * ============================================================================
 * 
 * 【是什么】
 *   游戏中的砖块对象，是玩家需要击破的目标。砖块有两种类型：
 *   普通砖块（green）和金色砖块（gold，更难打，分值更高）。
 * 
 * 【为什么】
 *   砖块是游戏的关键元素，定义了游戏的难度和目标。通过击破所有砖块
 *   来完成关卡。砖块的两种类型增加了游戏的多样性和视觉反馈。
 * 
 * 【怎么用】
 *   // 创建一个砖块（随机可能是普通或金色）
 *   Brick brick(100.0f, 50.0f, 60.0f, 20.0f, GREEN);
 *   
 *   // 检测碰撞
 *   if (ball.BounceRect(brick.GetRect())) {
 *       score += brick.IsGolden() ? 50 : 10;  // 金色砖块更值钱
 *       brick.SetActive(false);  // 摧毁砖块
 *   }
 *   
 *   // 每帧更新（通常没什么可做）
 *   brick.Update();
 *   
 *   // 绘制砖块
 *   brick.Draw();
 * 
 * ============================================================================
 */

#ifndef BRICK_H
#define BRICK_H

#include "GameObject.h"
#include <cstdlib>

/**
 * 砖块类 - 管理游戏中的可破坏砖块
 * 
 * 功能：
 *   - 砖块状态管理（活跃/已摧毁）
 *   - 砖块类型管理（普通/金色）
 *   - 碰撞检测（通过GetRect方法）
 *   - 视觉表现（不同颜色和类型）
 * 
 * 特性：
 *   - 20%的概率生成金色砖块（更值钱）
 *   - 被击中后可以摧毁（标记为inactive）
 */
class Brick : public GameObject {
private:
    float width;               // 砖块的宽度
    float height;              // 砖块的高度
    Color color;               // 砖块的基础颜色（普通砖块使用此颜色）
    bool active;               // 砖块是否活跃（false表示已被摧毁）
    bool isGolden;             // 是否是金色砖块（更值钱但更难打）

public:
    /**
     * 构造函数 - 创建一个新的砖块
     * 
     * 特性：
     *   - 有20%的概率生成金色砖块
     *   - 金色砖块显示为GOLD颜色
     *   - 普通砖块显示为指定的颜色
     * 
     * @param x 砖块的X坐标
     * @param y 砖块的Y坐标
     * @param w 砖块的宽度
     * @param h 砖块的高度
     * @param c 砖块的基础颜色（普通砖块使用，默认绿色）
     */
    Brick(float x, float y, float w, float h, Color c = GREEN)
        : GameObject({ x, y }), width(w), height(h), color(c), active(true), 
          isGolden((rand() % 100) < 20) {
    }

    /**
     * 更新 - 砖块是静态的，没有什么需要更新
     * 此方法为空，因为砖块不需要每帧更新状态
     */
    void Update() override {
    }

    /**
     * 绘制 - 将砖块渲染到屏幕上
     * 
     * 逻辑：
     *   1. 如果已摧毁（inactive），不渲染
     *   2. 如果是金色砖块，使用GOLD颜色；否则使用基础颜色
     */
    void Draw() override {
        if (!active) {
            return;
        }
        DrawRectangleRec(GetRect(), isGolden ? GOLD : color);
    }

    /**
     * 是否活跃 - 检查砖块是否仍然存在
     * @return 砖块是否活跃（true = 还没被摧毁，false = 已被摧毁）
     */
    bool IsActive() const {
        return active;
    }

    /**
     * 设置活跃状态 - 改变砖块的活跃状态
     * 通常在球击中时设置为false来摧毁砖块
     * @param a 砖块是否应该活跃
     */
    void SetActive(bool a) {
        active = a;
    }

    /**
     * 是否金色砖块 - 检查这是否是一个金色砖块
     * 金色砖块获得的分数更高，但不需要特殊处理
     * @return 砖块是否是金色的
     */
    bool IsGolden() const {
        return isGolden;
    }

    /**
     * 获取矩形 - 获取砖块的边界矩形（用于碰撞检测）
     * @return 砖块的矩形区域
     */
    Rectangle GetRect() const {
        return { position.x, position.y, width, height };
    }
};

#endif