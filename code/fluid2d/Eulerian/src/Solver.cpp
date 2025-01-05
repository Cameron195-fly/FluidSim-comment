#include "Eulerian/include/Solver.h"
#include "Configure.h"

namespace FluidSimulation
{
    namespace Eulerian2d
    {
        // 构造函数,初始化求解器并重置网格
        Solver::Solver(MACGrid2d &grid) : mGrid(grid)
        {
            mGrid.reset();
        }

        // 求解流体方程
        void Solver::solve()
        {
            // TODO
            // 求解流体模拟的主要步骤:
            // 1. 平流(advection)
            // 2. 计算外力(external forces)
            // 3. 投影(projection)
            // ...
        }
    }
}
