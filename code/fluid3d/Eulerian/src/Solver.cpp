#include "fluid3d/Eulerian/include/Solver.h"
#include "Configure.h"
#include "Global.h"

namespace FluidSimulation
{
    namespace Eulerian3d
    {
        Solver::Solver(MACGrid3d &grid) : mGrid(grid)
        {
            // 初始化时重置网格
            mGrid.reset();
        }

        void Solver::solve()
        {
            // TODO: 实现三维流体求解
            // 主要步骤包括:
            // 1. 平流(advection)
            // 2. 计算外力(如浮力)
            // 3. 投影(projection)
            // 4. 边界处理
        }
    }
}
