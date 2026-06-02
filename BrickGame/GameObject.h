/**
 * ============================================================================
 * GameObject.h - 游戏对象基类
 * ============================================================================
 * 
 * 【是什么】
 *   游戏中所有动态对象的抽象基类，定义了游戏对象必须实现的接口。
 *   所有可见的游戏对象（球、板、砖块等）都继承自此类。
 * 
 * 【为什么】
 *   提供统一的对象管理接口，使得不同类型的游戏对象可以通过多态的方式
 *   被统一管理，提高代码的可维护性和扩展性。
 * 
 * 【怎么用】
 *   继承此类并实现 Update() 和 Draw() 方法：
 *   
 *   class MyObject : public GameObject {
 *   public:
 *       void Update() override {
 *           // 更新逻辑
 *       }
 *       void Draw() override {
 *           // 绘制逻辑
 *       }
 *   };
 * 
 * ============================================================================
 */

#ifndef GAMEOBJECT_H
#define GAMEOBJECT_H

#include "raylib.h"

/**
 * 游戏对象基类 - 所有动态游戏对象的抽象基类
 * 
 * 职责：
 *   - 提供位置属性
 *   - 定义更新和渲染的虚函数接口
 */
class GameObject {
protected:
    Vector2 position;  // 对象在世界空间中的位置坐标

public:
    /**
     * 构造函数 - 初始化游戏对象
     * @param pos 对象的初始位置，默认为原点 (0, 0)
     */
    GameObject(Vector2 pos = { 0, 0 }) : position(pos) {
    }

    /**
     * 虚析构函数 - 支持多态销毁
     */
    virtual ~GameObject() {
    }

    /**
     * 更新 - 每帧调用，更新对象状态
     * 子类必须实现此方法来定义对象的更新逻辑
     */
    virtual void Update() = 0;

    /**
     * 绘制 - 每帧调用，在屏幕上渲染对象
     * 子类必须实现此方法来定义对象的渲染方式
     */
    virtual void Draw() = 0;

    /**
     * 获取位置 - 获取对象当前的世界坐标
     * @return 对象的位置向量
     */
    Vector2 GetPosition() const {
        return position;
    }

    /**
     * 设置位置 - 改变对象在世界空间中的位置
     * @param pos 新的位置坐标
     */
    void SetPosition(Vector2 pos) {
        position = pos;
    }
};

#endif