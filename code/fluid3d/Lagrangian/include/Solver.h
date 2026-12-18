#pragma once
#ifndef __LAGRANGIAN_3D_SOLVER_H__
#define __LAGRANGIAN_3D_SOLVER_H__

#include <vector>
#include "ParticleSystem3d.h"
#include "Global.h"
#include "Configure.h"
#include <iostream>

namespace FluidSimulation
{
    namespace Lagrangian3d
    {
        // 拉格朗日法流体求解器类
        // 负责求解基于粒子的三维流体动力学方程（SPH 方法），
        // 同时完成粒子的生成（喷泉发射器）与消亡（回收水池底部的粒子）
        class Solver
        {
        public:
            Solver(ParticleSystem3d &ps);

            void solve();                         // 求解流体方程（一步仿真）

        private:
            void emitParticles();                 // 1. 粒子生成：在喷口处生成新粒子
            void computeDensity();                // 2. 计算密度（SPH 核函数加权求和）
            void computeAcceleration();           // 3. 计算压强、粘性力与重力产生的加速度
            void integrate();                     // 4. 显式欧拉积分更新速度与位置
            void handleBoundary();                // 5. 容器边界碰撞检测
            void removeDeadParticles();           // 6. 粒子消亡：回收/删除粒子

            // 取出粒子所属块的第 k 个邻域块中的粒子下标区间 [x, y)
            // k = 0..26 对应 3x3x3 邻域，块中无粒子时返回 (0, 0)
            glm::uvec2 getNeighborRange(uint32_t blockId, int32_t k);

        private:
            ParticleSystem3d &mPs;                // 粒子系统引用

            float mEmitAccumulator = 0.0f;        // 发射时间累加器（控制发射速率）
            Glb::RandomGenerator mRandom;         // 随机数生成器（用于喷射扰动）
            std::vector<char> mDeadFlags;         // 粒子消亡标记（复用以避免每步申请内存）
        };
    }
}

#endif
