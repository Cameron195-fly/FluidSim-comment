#pragma once
#ifndef __CONFIGURE_H__
#define __CONFIGURE_H__

#include <iostream>
#include <string>
#include "Component.h"
#include <vector>
#include "glm/glm.hpp"

// 线性插值宏定义
#define LERP(a, b, t) (1 - t) * a + t *b

#ifndef __MINMAX_DEFINED
#define max(a, b) (((a) > (b)) ? (a) : (b))
#define min(a, b) (((a) < (b)) ? (a) : (b))
#endif

// 渲染相关参数
extern int imageWidth;      // 渲染图像宽度
extern int imageHeight;     // 渲染图像高度

extern int windowWidth;     // 窗口宽度
extern int windowHeight;    // 窗口高度

extern float fontSize;      // 字体大小

extern bool simulating;     // 是否正在模拟

namespace Eulerian2dPara
{
    // 烟雾源结构体
    struct SourceSmoke {
        glm::ivec2 position = glm::ivec2(0);    // 源位置
        glm::vec2 velocity = glm::vec2(0.0f);   // 初始速度
        float density = 0.0f;                    // 密度
        float temp = 0.0f;                       // 温度
    };

    extern int theDim2d[];                       // 网格维度
    extern std::vector<SourceSmoke> source;      // 烟雾源列表
    extern float theCellSize2d;                  // 网格单元大小
    extern bool addSolid;                        // 是否添加固体边界

    extern float dt;                             // 时间步长

    extern float contrast;                       // 渲染对比度
    extern int drawModel;                        // 渲染模式
    extern int gridNum;                          // 网格数量

    extern float airDensity;                     // 空气密度
    extern float ambientTemp;                    // 环境温度
    extern float boussinesqAlpha;                // Boussinesq力系数alpha
    extern float boussinesqBeta;                 // Boussinesq力系数beta
    extern float vorticityConst;                 // 涡量常数
}

namespace Eulerian3dPara
{
    // 烟雾源结构体
    struct SourceSmoke {
        glm::ivec3 position = glm::ivec3(0);    // 源位置
        glm::vec3 velocity = glm::vec3(0.0f);   // 初始速度
        float density = 0.0f;                    // 密度
        float temp = 0.0f;                       // 温度
    };

    extern int theDim3d[];                       // 网格维度
    extern float theCellSize3d;                  // 网格单元大小
    extern std::vector<SourceSmoke> source;      // 烟雾源列表
    extern bool addSolid;                        // 是否添加固体边界

    extern float contrast;                       // 渲染对比度
    extern bool oneSheet;                        // 是否只显示单层
    extern float distanceX;                      // X轴切片位置
    extern float distanceY;                      // Y轴切片位置
    extern float distanceZ;                      // Z轴切片位置
    extern bool xySheetsON;                      // 是否显示XY平面切片
    extern bool yzSheetsON;                      // 是否显示YZ平面切片
    extern bool xzSheetsON;                      // 是否显示XZ平面切片
    extern int drawModel;                        // 渲染模式
    extern int gridNumX;                         // X轴网格数
    extern int gridNumY;                         // Y轴网格数
    extern int gridNumZ;                         // Z轴网格数
    extern int xySheetsNum;                      // XY平面切片数量
    extern int yzSheetsNum;                      // YZ平面切片数量
    extern int xzSheetsNum;                      // XZ平面切片数量

    extern float dt;                             // 时间步长

    extern float airDensity;                     // 空气密度
    extern float ambientTemp;                    // 环境温度
    extern float boussinesqAlpha;                // Boussinesq力系数alpha
    extern float boussinesqBeta;                 // Boussinesq力系数beta
    extern float vorticityConst;                 // 涡量常数

}

namespace Lagrangian2dPara
{
    // 流体块结构体
    struct FluidBlock {
        glm::vec2 lowerCorner = glm::vec2(0.0f, 0.0f);   // 左下角坐标
        glm::vec2 upperCorner = glm::vec2(0.0f, 0.0f);   // 右上角坐标
        glm::vec2 initVel = glm::vec2(0.0f, 0.0f);       // 初始速度
        float particleSpace = 0.02f;                      // 粒子间距
    };

    extern float scale;                          // 缩放系数
    extern std::vector<FluidBlock> fluidBlocks;  // 流体块列表

    extern float dt;                             // 时间步长
    extern int substep;                          // 子步数
    extern float maxVelocity;                    // 最大速度
    extern float velocityAttenuation;            // 速度衰减系数
    extern float eps;                            // 边界处理误差

    extern float supportRadius;                  // 支持半径
    extern float particleRadius;                 // 粒子半径
    extern float particleDiameter;               // 粒子直径
    extern float gravityX;                       // X方向重力
    extern float gravityY;                       // Y方向重力
    extern float density;                        // 密度
    extern float stiffness;                      // 刚度
    extern float exponent;                       // 压力指数
    extern float viscosity;                      // 粘度
}

namespace Lagrangian3dPara
{
    // 流体块结构体
    struct FluidBlock {
        glm::vec3 lowerCorner = glm::vec3(0.0f, 0.0f, 0.0f);   // 左下前角坐标
        glm::vec3 upperCorner = glm::vec3(0.0f, 0.0f, 0.0f);   // 右上后角坐标
        glm::vec3 initVel = glm::vec3(0.0f, 0.0f, 0.0f);       // 初始速度
        float particleSpace = 0.02f;                            // 粒子间距
    };

    extern float scale;                          // 缩放系数
    extern std::vector<FluidBlock> fluidBlocks;  // 流体块列表

    extern float dt;                             // 时间步长
    extern int substep;                          // 子步数
    extern float maxVelocity;                    // 最大速度
    extern float velocityAttenuation;            // 速度衰减系数
    extern float eps;                            // 边界处理误差

    extern float supportRadius;                  // 支持半径
    extern float particleRadius;                 // 粒子半径
    extern float particleDiameter;               // 粒子直径

    extern float gravityX;                       // X方向重力
    extern float gravityY;                       // Y方向重力
    extern float gravityZ;                       // Z方向重力

    extern float density;                        // 密度
    extern float stiffness;                      // 刚度
    extern float exponent;                       // 压力指数
    extern float viscosity;                      // 粘度
}

// 资源路径
extern std::string shaderPath;                   // 着色器文件路径
extern std::string picturePath;                  // 图片文件路径

// 组件列表
extern std::vector<Glb::Component *> methodComponents;

#endif
