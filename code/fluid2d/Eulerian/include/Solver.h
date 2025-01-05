#pragma once
#ifndef __EULERIAN_2D_SOLVER_H__
#define __EULERIAN_2D_SOLVER_H__

#include "MACGrid2d.h"
#include "Configure.h"

namespace FluidSimulation
{
	namespace Eulerian2d
	{
		// 欧拉法流体求解器类
		// 负责求解流体动力学方程
		class Solver
		{
		public:
			Solver(MACGrid2d &grid);

			void solve();                         // 求解流体方程

		private:
			MACGrid2d &mGrid;                    // MAC网格引用
		};
	}
}

#endif
