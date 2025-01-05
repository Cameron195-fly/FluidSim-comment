#pragma once
#ifndef __EULERIAN_3D_MACGRID_3D_H__
#define __EULERIAN_3D_MACGRID_3D_H__

#include <windows.h>
#include <glm/glm.hpp>
#include "GridData3d.h"
#include <Logger.h>

namespace FluidSimulation
{
    namespace Eulerian3d
    {
        // MAC(Marker-And-Cell)网格类
        // 用于存储和处理三维流体模拟中的各种场
        class MACGrid3d
        {
            friend MACGrid3d;

        public:
            // 网格方向枚举
            enum Direction
            {
                X,  // X方向
                Y,  // Y方向
                Z   // Z方向
            };

            MACGrid3d();
            ~MACGrid3d();
            MACGrid3d(const MACGrid3d &orig);
            MACGrid3d &operator=(const MACGrid3d &orig);

            void initialize();                     // 初始化网格
            void reset();                         // 重置所有场
            void createSolids();                  // 创建固体边界
            void updateSources();                 // 更新烟雾源

            // 获取各种场的值
            glm::vec3 getVelocity(const glm::vec3 &pt);      // 获取速度
            double getVelocityX(const glm::vec3 &pt);        // 获取X方向速度
            double getVelocityY(const glm::vec3 &pt);        // 获取Y方向速度
            double getVelocityZ(const glm::vec3 &pt);        // 获取Z方向速度
            double getTemperature(const glm::vec3 &pt);      // 获取温度
            double getDensity(const glm::vec3 &pt);          // 获取密度
            double getBoussinesqForce(const glm::vec3 &pos); // 获取浮力

            // 散度相关函数
            double getDivergence(int i, int j, int k);       // 计算散度
            double checkDivergence(int i, int j, int k);     // 检查散度
            bool checkDivergence();                          // 检查整个网格的散度

            // 半拉格朗日追踪
            glm::vec3 semiLagrangian(const glm::vec3 &pt, double dt);

            // 固体边界相关函数
            bool inSolid(const glm::vec3 &pt);                      // 检查点是否在固体内
            bool inSolid(const glm::vec3 &pt, int &i, int &j, int &k);  // 检查点是否在固体内并返回网格索引
            int isSolidCell(int i, int j, int k);                   // 检查单元格是否是固体
            int isSolidFace(int i, int j, int k, Direction d);      // 检查面是否是固体边界
            int numSolidCells();                                    // 统计固体单元格数量

            // 网格操作辅助函数
            bool isNeighbor(int i0, int j0, int k0, int i1, int j1, int k1);  // 检查两个单元格是否相邻
            double getPressureCoeffBetweenCells(int i0, int j0, int k0, int i1, int j1, int k1);  // 获取压力系数
            bool isValid(int i, int j, int k, Direction d);         // 检查索引是否有效
            int getIndex(int i, int j, int k);                      // 获取一维索引
            void getCell(int index, int &i, int &j, int &k);       // 从一维索引获取网格坐标

            // 获取网格点坐标
            glm::vec3 getCenter(int i, int j, int k);              // 获取中心点坐标
            glm::vec3 getLeft(int i, int j, int k);                // 获取左边界点坐标
            glm::vec3 getRight(int i, int j, int k);               // 获取右边界点坐标
            glm::vec3 getTop(int i, int j, int k);                 // 获取上边界点坐标
            glm::vec3 getBottom(int i, int j, int k);              // 获取下边界点坐标
            glm::vec3 getFront(int i, int j, int k);               // 获取前边界点坐标
            glm::vec3 getBack(int i, int j, int k);                // 获取后边界点坐标

            // 渲染相关函数
            glm::vec4 getRenderColor(int i, int j, int k);         // 获取渲染颜色
            glm::vec4 getRenderColor(const glm::vec3 &pt);         // 获取渲染颜色

        public:
            Glb::GridData3dX mU;     // X方向速度场
            Glb::GridData3dY mV;     // Y方向速度场
            Glb::GridData3dZ mW;     // Z方向速度场
            Glb::CubicGridData3d mD; // 密度场
            Glb::CubicGridData3d mT; // 温度场
            Glb::GridData3d mSolid;  // 固体标记场

            float cellSize;       // 网格单元大小
            int dim[3];          // 网格维度

        protected:
            // 射线与固体cell相交检测
            bool intersects(const glm::vec3 &wPos, const glm::vec3 &wDir, int i, int j, int k, double &time);
        };

        // 遍历所有单元格的宏
        #define FOR_EACH_CELL                                                    \
            for (int k = 0; k < Eulerian3dPara::theDim3d[MACGrid3d::Z]; k++)     \
                for (int j = 0; j < Eulerian3dPara::theDim3d[MACGrid3d::Y]; j++) \
                    for (int i = 0; i < Eulerian3dPara::theDim3d[MACGrid3d::X]; i++)

        // 遍历所有面的宏
        #define FOR_EACH_FACE                                                        \
            for (int k = 0; k < Eulerian3dPara::theDim3d[MACGrid3d::Z] + 1; k++)     \
                for (int j = 0; j < Eulerian3dPara::theDim3d[MACGrid3d::Y] + 1; j++) \
                    for (int i = 0; i < Eulerian3dPara::theDim3d[MACGrid3d::X] + 1; i++)
    }
}

#endif