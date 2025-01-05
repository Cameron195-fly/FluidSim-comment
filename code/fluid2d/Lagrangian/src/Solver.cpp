#include "Lagrangian/include/Solver.h"
#include "Global.h"
#include <iostream>
#include <algorithm>

namespace FluidSimulation
{

    namespace Lagrangian2d
    {
        // 构造函数,保存对粒子系统的引用
        Solver::Solver(ParticleSystem2d &ps) : mPs(ps)
        {
        }

        // 求解流体方程
        void Solver::solve()
        {
            // TODO
            // 求解流体模拟的主要步骤:
            // 1. 计算密度
            // 2. 计算压力
            // 3. 计算加速度
            // 4. 更新速度和位置
            // 5. 边界检查
            // 6. 更新块ID
            // ...
        }
    }
}
