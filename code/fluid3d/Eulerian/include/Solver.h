#pragma once
#ifndef __EULERIAN_3D_SOLVER_H__
#define __EULERIAN_3D_SOLVER_H__

#include "MACGrid3d.h"
#include "Configure.h"

namespace FluidSimulation
{
	namespace Eulerian3d
	{
		// 欧拉法流体求解器类
		// 负责求解三维流体动力学方程
		class Solver
		{
		public:
			Solver(MACGrid3d &grid);

			void solve();                         // 求解流体方程

		private:
			MACGrid3d &mGrid;                    // MAC网格引用
		};
	}
}

#endif
