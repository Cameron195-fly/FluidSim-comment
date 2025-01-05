#include "MACGrid2d.h"
#include "Configure.h"
#include <math.h>
#include <map>
#include <stdio.h>

namespace FluidSimulation
{
    namespace Eulerian2d
    {
        // 构造函数,初始化网格参数
        MACGrid2d::MACGrid2d()
        {
            cellSize = Eulerian2dPara::theCellSize2d;
            dim[0] = Eulerian2dPara::theDim2d[0];
            dim[1] = Eulerian2dPara::theDim2d[1];
            initialize();
        }

        // 拷贝构造函数
        MACGrid2d::MACGrid2d(const MACGrid2d &orig)
        {
            mU = orig.mU;  // x方向速度场
            mV = orig.mV;  // y方向速度场
            mD = orig.mD;  // 密度场
            mT = orig.mT;  // 温度场
            mSolid = orig.mSolid;  // 固体边界
        }

        // 赋值运算符
        MACGrid2d &MACGrid2d::operator=(const MACGrid2d &orig)
        {
            if (&orig == this) {
                return *this;
            }
            mU = orig.mU;
            mV = orig.mV;
            mD = orig.mD;
            mT = orig.mT;
            mSolid = orig.mSolid;

            return *this;
        }

        MACGrid2d::~MACGrid2d()
        {
        }

        // 重置所有场到初始状态
        void MACGrid2d::reset()
        {
            mU.initialize(0.0);  // 速度场初始化为0
            mV.initialize(0.0);
            mD.initialize(0.0);  // 密度场初始化为0
            mT.initialize(Eulerian2dPara::ambientTemp);  // 温度场初始化为环境温度
        }

        // 创建固体边界
        void MACGrid2d::createSolids()
        {
            mSolid.initialize();
            if (Eulerian2dPara::addSolid) {
                // 在中间添加一个水平的固体障碍物
                int j = dim[1] / 2;
                for (int i = dim[0] / 4; i < dim[0] * 3 / 4; i++) {
                    mSolid(i, j) = 1;
                }
            }
        }

        // 更新烟雾源
        void MACGrid2d::updateSources()
        {
            for (int i = 0; i < Eulerian2dPara::source.size(); i++) {
                int x = Eulerian2dPara::source[i].position.x;
                int y = Eulerian2dPara::source[i].position.y;
                // 在源位置设置温度、密度和速度
                mT(x, y) = Eulerian2dPara::source[i].temp;
                mD(x, y) = Eulerian2dPara::source[i].density;
                mU(x, y) = Eulerian2dPara::source[i].velocity.x;
                mV(x, y) = Eulerian2dPara::source[i].velocity.y;
            }
        }

        // 初始化网格
        void MACGrid2d::initialize()
        {
            reset();
            createSolids();
            // 确保初始状态下散度为0
            assert(checkDivergence());
        }

        // 计算Boussinesq浮力
        double MACGrid2d::getBoussinesqForce(const glm::vec2 &pos)
        {
            double temperature = getTemperature(pos);
            double smokeDensity = getDensity(pos);

            // 浮力 = -α*ρ + β*(T-T_ambient)
            double yforce = -Eulerian2dPara::boussinesqAlpha * smokeDensity +
                            Eulerian2dPara::boussinesqBeta * (temperature - Eulerian2dPara::ambientTemp);

            return yforce;
        }

        // 计算给定位置的速度场散度
        double MACGrid2d::getDivergence(int i, int j)
        {
            // 考虑固体边界的速度散度计算
            double x1 = isSolidCell(i + 1, j) ? 0.0 : mU(i + 1, j);
            double x0 = isSolidCell(i - 1, j) ? 0.0 : mU(i, j);

            double y1 = isSolidCell(i, j + 1) ? 0.0 : mV(i, j + 1);
            double y0 = isSolidCell(i, j - 1) ? 0.0 : mV(i, j);

            double xdiv = x1 - x0;
            double ydiv = y1 - y0;
            double div = (xdiv + ydiv) / cellSize;

            return div;
        }

        // 检查给定位置的散度(不考虑固体边界)
        double MACGrid2d::checkDivergence(int i, int j)
        {
            double x1 = mU(i + 1, j);
            double x0 = mU(i, j);
            double y1 = mV(i, j + 1);
            double y0 = mV(i, j);
            double xdiv = x1 - x0;
            double ydiv = y1 - y0;
            double div = (xdiv + ydiv) / cellSize;
            return div;
        }

        // 检查整个网格的散度
        bool MACGrid2d::checkDivergence()
        {
            FOR_EACH_CELL
            {
                double div = checkDivergence(i, j);
                if (fabs(div) > 0.01)  // 散度阈值
                {
                    return false;
                }
            }
            return true;
        }

        // 半拉格朗日追踪
        glm::vec2 MACGrid2d::semiLagrangian(const glm::vec2 &pt, double dt)
        {
            // 获取当前点的速度
            glm::vec2 vel = getVelocity(pt);
            // 反向追踪到上一时刻的位置
            glm::vec2 pos = pt - vel * (float)dt;

            // 确保位置在网格范围内
            pos[0] = max(0.0, min((dim[0] - 1) * cellSize, pos[0]));
            pos[1] = max(0.0, min((dim[1] - 1) * cellSize, pos[1]));

            int i, j;
            // 如果当前点在固体内
            if (inSolid(pt, i, j))
            {
                double t = 0;
                // 计算与固体的相交时间
                if (intersects(pt, vel, i, j, t))
                {
                    pos = pt - vel * (float)t;
                }
                else
                {
                    Glb::Logger::getInstance().addLog("Error: something goes wrong during advection");
                }
            }
            return pos;
        }

        // 计算射线与固体cell的相交时间
        bool MACGrid2d::intersects(const glm::vec2 &wPos, const glm::vec2 &wDir, int i, int j, double &time)
        {
            glm::vec2 pos = getCenter(i, j);
            glm::vec2 rayStart = wPos - pos;
            glm::vec2 rayDir = wDir;

            // 射线-盒子相交测试
            double tmin = -9999999999.0;
            double tmax = 9999999999.0;

            double min = -0.5 * cellSize;
            double max = 0.5 * cellSize;

            // 对每个维度进行相交测试
            for (int i = 0; i < 3; i++)
            {
                double e = rayStart[i];
                double f = rayDir[i];
                if (fabs(f) > 0.000000001)
                {
                    double t1 = (min - e) / f;
                    double t2 = (max - e) / f;
                    if (t1 > t2)
                        std::swap(t1, t2);
                    if (t1 > tmin)
                        tmin = t1;
                    if (t2 < tmax)
                        tmax = t2;
                    if (tmin > tmax)
                        return false;
                    if (tmax < 0)
                        return false;
                }
                else if (e < min || e > max)
                    return false;
            }
            if (tmin >= 0)
            {
                time = tmin;
                return true;
            }
            else
            {
                time = tmax;
                return true;
            }
            return false;
        }

        // 获取网格索引
        int MACGrid2d::getIndex(int i, int j)
        {
            if (i < 0 || i > dim[0] - 1)
                return -1;
            if (j < 0 || j > dim[1] - 1)
                return -1;

            int col = i;
            int row = j * dim[0];
            return col + row;
        }

        // 从一维索引获取二维坐标
        void MACGrid2d::getCell(int index, int &i, int &j)
        {
            j = (int)index / dim[0]; // row
            i = index - j * dim[0];  // col
        }

        // 获取网格中心点坐标
        glm::vec2 MACGrid2d::getCenter(int i, int j)
        {
            double xstart = cellSize / 2.0;
            double ystart = cellSize / 2.0;

            double x = xstart + i * cellSize;
            double y = ystart + j * cellSize;
            return glm::vec2(x, y);
        }

        // 获取网格左边界点坐标
        glm::vec2 MACGrid2d::getLeft(int i, int j)
        {
            return getCenter(i, j) - glm::vec2(cellSize * 0.5, 0.0);
        }

        // 获取网格右边界点坐标
        glm::vec2 MACGrid2d::getRight(int i, int j)
        {
            return getCenter(i, j) + glm::vec2(cellSize * 0.5, 0.0);
        }

        // 获取网格上边界点坐标
        glm::vec2 MACGrid2d::getTop(int i, int j)
        {
            return getCenter(i, j) + glm::vec2(0.0, cellSize * 0.5);
        }

        // 获取网格下边界点坐标
        glm::vec2 MACGrid2d::getBottom(int i, int j)
        {
            return getCenter(i, j) - glm::vec2(0.0, cellSize * 0.5);
        }

        // 获取给定位置的速度
        glm::vec2 MACGrid2d::getVelocity(const glm::vec2 &pt)
        {
            if (inSolid(pt))
            {
                return glm::vec2(0, 0);  // 固体内速度为0
            }

            glm::vec2 vel;
            vel[0] = getVelocityX(pt);
            vel[1] = getVelocityY(pt);
            return vel;
        }

        // 获取X方向速度
        double MACGrid2d::getVelocityX(const glm::vec2 &pt)
        {
            return mU.interpolate(pt);
        }

        // 获取Y方向速度
        double MACGrid2d::getVelocityY(const glm::vec2 &pt)
        {
            return mV.interpolate(pt);
        }

        // 获取温度
        double MACGrid2d::getTemperature(const glm::vec2 &pt)
        {
            return mT.interpolate(pt);
        }

        // 获取密度
        double MACGrid2d::getDensity(const glm::vec2 &pt)
        {
            return mD.interpolate(pt);
        }

        // 统计固体单元格数量
        int MACGrid2d::numSolidCells()
        {
            int numSolid = 0;
            FOR_EACH_CELL { numSolid += mSolid(i, j); }
            return numSolid;
        }

        // 检查点是否在固体内
        bool MACGrid2d::inSolid(const glm::vec2 &pt)
        {
            int i, j, k;
            mSolid.getCell(pt, i, j);
            return isSolidCell(i, j) == 1;
        }

        bool MACGrid2d::inSolid(const glm::vec2 &pt, int &i, int &j)
        {
            mSolid.getCell(pt, i, j);
            return isSolidCell(i, j) == 1;
        }

        // 检查单元格是否是固体
        int MACGrid2d::isSolidCell(int i, int j)
        {
            // 检查是否是容器边界
            bool containerBoundary = (i < 0 || i > dim[0] - 1) ||
                                     (j < 0 || j > dim[1] - 1);

            // 检查是否是物体边界
            bool objectBoundary = (mSolid(i, j) == 1);

            return containerBoundary || objectBoundary ? 1 : 0;
        }

        // 检查面是否是固体边界
        int MACGrid2d::isSolidFace(int i, int j, MACGrid2d::Direction d)
        {
            // 检查容器边界
            if (d == X && (i == 0 || i == dim[0]))
                return 1;
            else if (d == Y && (j == 0 || j == dim[1]))
                return 1;

            // 检查物体边界
            if (d == X && (mSolid(i, j) || mSolid(i - 1, j)))
                return 1;
            if (d == Y && (mSolid(i, j) || mSolid(i, j - 1)))
                return 1;

            return 0;
        }

        // 检查两个单元格是否相邻
        bool MACGrid2d::isNeighbor(int i0, int j0, int i1, int j1)
        {
            if (abs(i0 - i1) == 1 && j0 == j1)
                return true;
            if (abs(j0 - j1) == 1 && i0 == i1)
                return true;
            return false;
        }

        // 获取压力系数
        double MACGrid2d::getPressureCoeffBetweenCells(
            int i, int j, int pi, int pj)
        {
            // 同一个cell
            if (i == pi && j == pj) // self
            {
                // 计算周围固体邻居的数量
                int numSolidNeighbors = (isSolidCell(i + 1, j) +
                                         isSolidCell(i - 1, j) +
                                         isSolidCell(i, j + 1) +
                                         isSolidCell(i, j - 1));
                // 返回非固体边界的数量
                return 4.0 - numSolidNeighbors; // 二维，4个邻居
            }
            // 如果两个是邻居且后者为固体，返回-1
            if (isNeighbor(i, j, pi, pj) && !isSolidCell(pi, pj))
                return -1.0;
            // 不是邻居返回0
            return 0.0;
        }

        // 获取渲染颜色
        glm::vec4 MACGrid2d::getRenderColor(int i, int j)
        {
            double value = mD(i, j);
            return glm::vec4(1.0, 1.0, 1.0, value);
        }

        glm::vec4 MACGrid2d::getRenderColor(const glm::vec2 &pt)
        {
            double value = getDensity(pt);
            return glm::vec4(value, value, value, value);
        }

        // 检查索引是否有效
        bool MACGrid2d::isValid(int i, int j, MACGrid2d::Direction d)
        {
            switch (d)
            {
            case X:
                return (i >= 0 && i < dim[X] + 1 &&
                        j >= 0 && j < dim[Y]);
            case Y:
                return (i >= 0 && i < dim[X] &&
                        j >= 0 && j < dim[Y] + 1);
            }
            Glb::Logger::getInstance().addLog("Error: bad direction");
            return false;
        }
    }
}