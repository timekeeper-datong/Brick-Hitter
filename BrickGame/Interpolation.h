/**
 * ============================================================================
 * Interpolation.h - 客户端插值平滑
 * ============================================================================
 * 
 * 【是什么】
 *   提供插值和缓动函数，用于在网络延迟下平滑远程对象的位置。使用各种
 *   缓动算法（Smoothstep、EaseOut等）让对象在两个位置之间平滑过渡，
 *   避免网络传输导致的位置瞬移和抖动。
 * 
 * 【为什么】
 *   游戏网络传输的消息不是连续的，而是离散的。如果直接跳跃到新位置，
 *   远程对象会在屏幕上闪烁跳跃。通过插值，在每一帧中让对象向目标位置
 *   平滑移动，从而提升游戏的视觉连贯性和整体体验。
 * 
 * 【怎么用】
 *   // 创建一个要插值的对象
 *   InterpolationSmoothing::InterpolatedObject paddleObj;
 *   paddleObj.currentPos = {100, 500};
 *   paddleObj.targetPos = {100, 500};
 *   paddleObj.interpolationSpeed = 0.25f;  // 0-1，越大越快
 *   
 *   // 接收到网络消息时，更新目标位置
 *   paddleObj.targetPos = receivedPosition;
 *   paddleObj.isInterpolating = true;
 *   
 *   // 每帧更新插值
 *   InterpolationSmoothing::UpdateInterpolation(paddleObj, deltaTime);
 *   
 *   // 使用当前位置渲染
 *   DrawRectangleV(paddleObj.currentPos, size, color);
 * 
 * ============================================================================
 */

#ifndef INTERPOLATION_H
#define INTERPOLATION_H

#include "raylib.h"
#include <cmath>

/**
 * 插值平滑命名空间 - 包含所有插值和缓动相关函数
 * 
 * 提供多种缓动算法供选择，以实现不同的平滑效果：
 *   - 线性：最简单，但看起来很呆板
 *   - Smoothstep：平滑曲线，加速度改变平缓
 *   - EaseOut系列：开始快，结束慢，看起来更自然
 */
class InterpolationSmoothing {
public:
    /**
     * 插值对象结构体 - 存储需要插值的对象的状态
     * 
     * 成员：
     *   - currentPos：当前显示的位置
     *   - targetPos：网络接收到的目标位置
     *   - lastPos：上一帧的位置（用于速度计算）
     *   - interpolationSpeed：插值速度（0-1，1表示一帧内完成）
     *   - isInterpolating：是否正在插值
     */
    struct InterpolatedObject {
        Vector2 currentPos;             // 当前位置（每帧更新）
        Vector2 targetPos;              // 目标位置（来自网络）
        Vector2 lastPos;                // 上一帧位置
        float interpolationSpeed;       // 平滑速度（0-1，越大越快）
        bool isInterpolating;           // 是否正在插值中
    };

    /**
     * 线性插值 - 两点之间的直线插值
     * 
     * 公式：result = from + (to - from) * t
     * 其中 t ∈ [0, 1]
     * 
     * 特点：
     *   - 最简单的插值方式
     *   - 看起来有点机械和生硬
     *   - 适合速度均匀的情况
     * 
     * @param from 起点
     * @param to 终点
     * @param t 插值参数（0=起点，1=终点）
     * @return 插值结果
     */
    static Vector2 LerpVector(Vector2 from, Vector2 to, float t) {
        t = (t < 0) ? 0 : (t > 1) ? 1 : t;
        Vector2 result;
        result.x = from.x + (to.x - from.x) * t;
        result.y = from.y + (to.y - from.y) * t;
        return result;
    }

    /**
     * 平滑阶跃插值 (Smoothstep) - 使用平滑曲线的插值
     * 
     * 公式：smoothT = t² * (3 - 2t)，然后再进行线性插值
     * 这产生了一条平滑的S形曲线
     * 
     * 特点：
     *   - 开始和结束处平缓
     *   - 中间加速度较快
     *   - 看起来很自然，是最常用的方法
     * 
     * @param from 起点
     * @param to 终点
     * @param t 插值参数（0=起点，1=终点）
     * @return 插值结果
     */
    static Vector2 SmootstepVector(Vector2 from, Vector2 to, float t) {
        t = (t < 0) ? 0 : (t > 1) ? 1 : t;
        float smoothT = t * t * (3.0f - 2.0f * t);  // smoothstep函数
        return LerpVector(from, to, smoothT);
    }

    /**
     * 弹性缓动 (Ease Out Elastic) - 模拟弹簧效果
     * 
     * 特点：
     *   - 接近目标时会超过然后弹回
     *   - 产生弹簧效果
     *   - 看起来很活泼
     *   - 适合需要强调运动的场景
     * 
     * @param t 时间参数（0-1）
     * @return 缓动结果
     */
    static float EaseOutElastic(float t) {
        if (t == 0) return 0;
        if (t == 1) return 1;

        float p = 0.3f;
        float a = 1.0f;
        float s = p / 4.0f;

        return a * powf(2, -10 * t) * sinf((t - s) * (2 * PI) / p) + 1;
    }

    /**
     * 立方缓动 (Ease Out Cubic) - 快速开始，缓慢结束
     * 
     * 公式：easeOut(t) = (t-1)³ + 1
     * 
     * 特点：
     *   - 开始很快，结束很缓
     *   - 产生自然的减速感
     *   - 适合物体运动停止的场景
     * 
     * @param t 时间参数（0-1）
     * @return 缓动结果
     */
    static float EaseOutCubic(float t) {
        float f = t - 1;
        return f * f * f + 1;
    }

    /**
     * 二次缓动 (Ease Out Quad) - 快速开始，缓慢结束（较轻微）
     * 
     * 公式：easeOut(t) = 1 - (1-t)²
     * 
     * 特点：
     *   - 效果比EaseOutCubic轻微
     *   - 更日常和微妙
     *   - 适合大部分平滑场景
     * 
     * @param t 时间参数（0-1）
     * @return 缓动结果
     */
    static float EaseOutQuad(float t) {
        return 1 - (1 - t) * (1 - t);
    }

    /**
     * 更新插值对象位置 - 每帧调用以推进插值
     * 
     * 算法流程：
     *   1. 如果不在插值中，直接跳到目标位置
     *   2. 计算当前位置到目标位置的距离
     *   3. 如果距离很小（< 1像素），直接到达并停止插值
     *   4. 否则，使用缓动函数计算当前帧应该到达的位置
     *   5. 如果到达目标，停止插值
     * 
     * @param obj 要更新的插值对象（传引用）
     * @param deltaTime 上一帧的时间间隔（秒）
     */
    static void UpdateInterpolation(InterpolatedObject& obj, float deltaTime) {
        if (!obj.isInterpolating) {
            obj.currentPos = obj.targetPos;
            return;
        }

        float distance = sqrtf((obj.targetPos.x - obj.currentPos.x) * (obj.targetPos.x - obj.currentPos.x) +
            (obj.targetPos.y - obj.currentPos.y) * (obj.targetPos.y - obj.currentPos.y));

        // 如果距离很小，直接设置目标位置
        if (distance < 1.0f) {
            obj.currentPos = obj.targetPos;
            obj.isInterpolating = false;
            return;
        }

        // 基于速度进行插值
        float step = obj.interpolationSpeed * deltaTime;

        // 使用缓动函数
        if (step < 1.0f) {
            float easedStep = EaseOutQuad(step);
            obj.currentPos = LerpVector(obj.currentPos, obj.targetPos, easedStep);
        }
        else {
            obj.currentPos = obj.targetPos;
            obj.isInterpolating = false;
        }
    }

    // 设置新的目标位置并启动插值
    static void SetTargetPosition(InterpolatedObject& obj, Vector2 newTarget, float smoothness = 0.15f) {
        obj.lastPos = obj.currentPos;
        obj.targetPos = newTarget;
        obj.interpolationSpeed = smoothness;
        obj.isInterpolating = true;
    }

    // 为球创建插值对象
    static InterpolatedObject CreateBallInterpolation(Vector2 pos) {
        InterpolatedObject obj;
        obj.currentPos = pos;
        obj.targetPos = pos;
        obj.lastPos = pos;
        obj.interpolationSpeed = 0.2f;
        obj.isInterpolating = false;
        return obj;
    }

    // 为板创建插值对象
    static InterpolatedObject CreatePaddleInterpolation(Vector2 pos) {
        InterpolatedObject obj;
        obj.currentPos = pos;
        obj.targetPos = pos;
        obj.lastPos = pos;
        obj.interpolationSpeed = 0.25f;
        obj.isInterpolating = false;
        return obj;
    }

    // 位置缓存用于预测
    class PositionPredictor {
    private:
        Vector2 lastPos;
        Vector2 lastVelocity;
        float predictionFactor;  // 预测因子（0-1）

    public:
        PositionPredictor()
            : lastPos({ 0, 0 }), lastVelocity({ 0, 0 }), predictionFactor(0.1f) {
        }

        // 基于历史速度预测下一个位置
        Vector2 PredictNextPosition(Vector2 currentPos, float deltaTime) {
            Vector2 velocity = {
                currentPos.x - lastPos.x,
                currentPos.y - lastPos.y
            };

            // 计算平滑的速度
            lastVelocity.x = lastVelocity.x * 0.7f + velocity.x * 0.3f;
            lastVelocity.y = lastVelocity.y * 0.7f + velocity.y * 0.3f;

            lastPos = currentPos;

            // 预测位置
            Vector2 result;
            result.x = currentPos.x + lastVelocity.x * predictionFactor * deltaTime;
            result.y = currentPos.y + lastVelocity.y * predictionFactor * deltaTime;
            return result;
        }

        void SetPredictionFactor(float factor) {
            predictionFactor = (factor < 0) ? 0 : (factor > 1) ? 1 : factor;
        }

        Vector2 GetLastVelocity() const {
            return lastVelocity;
        }
    };
};

#endif // INTERPOLATION_H