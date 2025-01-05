#pragma once
#ifndef __PARTICAL_SYSTEM_2D_H__
#define __PARTICAL_SYSTEM_2D_H__

#include <vector>
#include <list>
#include <glm/glm.hpp>
#include "Global.h"
#include "Configure.h"

namespace FluidSimulation
{
    namespace Lagrangian2d
    {
        // 粒子信息结构体
        struct ParticleInfo2d
        {
            alignas(8) glm::vec2 position;      // 位置
            alignas(8) glm::vec2 velocity;      // 速度
            alignas(8) glm::vec2 accleration;   // 加速度
            alignas(4) float density;           // 密度
            alignas(4) float pressure;          // 压力
            alignas(4) float pressDivDens2;     // 压力除以密度平方
            alignas(4) uint32_t blockId;        // 所在块的ID
        };

        // 粒子系统类
        // 管理流体粒子和空间划分
        class ParticleSystem2d
        {
        public:
            ParticleSystem2d();
            ~ParticleSystem2d();

            // 容器和流体块操作
            void setContainerSize(glm::vec2 containerCorner, glm::vec2 containerSize);  // 设置容器大小
            int32_t addFluidBlock(glm::vec2 corner, glm::vec2 size, glm::vec2 v0, float particleSpace);  // 添加流体块
            
            // 空间划分相关
            uint32_t getBlockIdByPosition(glm::vec2 position);  // 根据位置获取块ID
            void updateBlockInfo();                             // 更新块信息

        public:
            // 粒子参数
            float supportRadius;     // 支持半径
            float supportRadius2;    // 支持半径平方
            float particleRadius;    // 粒子半径
            float particleDiameter;  // 粒子直径
            float particleVolume;    // 粒子体积

            // 粒子数据
            std::vector<ParticleInfo2d> particles;  // 粒子数组

            // 容器参数
            glm::vec2 lowerBound;     // 容器下边界
            glm::vec2 upperBound;     // 容器上边界
            glm::vec2 containerCenter; // 容器中心
            float scale;              // 缩放系数
            
            // 空间划分参数
            glm::uvec2 blockNum;                // 块数量
            glm::vec2 blockSize;                // 块大小
            std::vector<glm::uvec2> blockExtens;// 块范围
            std::vector<int32_t> blockIdOffs;   // 块偏移
        };
    }
}

#endif
