#pragma once
#ifndef __MAC_GRID_2D_H__
#define __MAC_GRID_2D_H__

#include <glm/glm.hpp>
#include "GridData2d.h"
#include "Logger.h"

namespace FluidSimulation
{
    namespace Eulerian2d
    {
        // MAC(Marker-And-Cell)网格类
        // 用于存储和处理流体模拟中的各种场
        class MACGrid2d
        {
        public:
            // 网格方向枚举
            enum Direction
            {
                X = 0,
                Y = 1
            };

            MACGrid2d();
            MACGrid2d(const MACGrid2d &orig);
            virtual ~MACGrid2d();

            MACGrid2d &operator=(const MACGrid2d &orig);

            void initialize();                     // 初始化网格
            void reset();                         // 重置所有场
            void createSolids();                  // 创建固体边界
            void updateSources();                 // 更新烟雾源

            // 获取各种场的值
            double getBoussinesqForce(const glm::vec2 &pos);  // 获取浮力
            glm::vec2 getVelocity(const glm::vec2 &pt);      // 获取速度
            double getVelocityX(const glm::vec2 &pt);        // 获取X方向速度
            double getVelocityY(const glm::vec2 &pt);        // 获取Y方向速度
            double getTemperature(const glm::vec2 &pt);      // 获取温度
            double getDensity(const glm::vec2 &pt);          // 获取密度

            // 散度相关函数
            double getDivergence(int i, int j);              // 计算散度
            double checkDivergence(int i, int j);            // 检查散度
            bool checkDivergence();                          // 检查整个网格的散度

            // 半拉格朗日追踪
            glm::vec2 semiLagrangian(const glm::vec2 &pt, double dt);

            // 固体边界相关函数
            bool inSolid(const glm::vec2 &pt);                      // 检查点是否在固体内
            bool inSolid(const glm::vec2 &pt, int &i, int &j);     // 检查点是否在固体内并返回网格索引
            int isSolidCell(int i, int j);                         // 检查单元格是否是固体
            int isSolidFace(int i, int j, Direction d);            // 检查面是否是固体边界
            int numSolidCells();                                   // 统计固体单元格数量

            // 网格操作辅助函数
            bool isNeighbor(int i0, int j0, int i1, int j1);      // 检查两个单元格是否相邻
            double getPressureCoeffBetweenCells(int i, int j, int pi, int pj);  // 获取压力系数
            bool isValid(int i, int j, Direction d);               // 检查索引是否有效
            int getIndex(int i, int j);                           // 获取一维索引
            void getCell(int index, int &i, int &j);              // 从一维索引获取网格坐标

            // 获取网格点坐标
            glm::vec2 getCenter(int i, int j);                    // 获取中心点坐标
            glm::vec2 getLeft(int i, int j);                      // 获取左边界点坐标
            glm::vec2 getRight(int i, int j);                     // 获取右边界点坐标
            glm::vec2 getTop(int i, int j);                       // 获取上边界点坐标
            glm::vec2 getBottom(int i, int j);                    // 获取下边界点坐标

            // 渲染相关函数
            glm::vec4 getRenderColor(int i, int j);               // 获取渲染颜色
            glm::vec4 getRenderColor(const glm::vec2 &pt);        // 获取渲染颜色

        public:
            GridData2dX mU;       // X方向速度场
            GridData2dY mV;       // Y方向速度场
            GridData2d mD;        // 密度场
            GridData2d mT;        // 温度场
            GridData2d mSolid;    // 固体标记场

            float cellSize;       // 网格单元大小
            int dim[2];          // 网格维度

        protected:
            // 射线与固体cell相交检测
            bool intersects(const glm::vec2 &wPos, const glm::vec2 &wDir, int i, int j, double &time);
        };
    }
}

#endif