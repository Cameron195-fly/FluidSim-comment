#pragma once
#ifndef __LAGRANGIAN_2D_RENDERER_H__
#define __LAGRANGIAN_2D_RENDERER_H__

#include <glad/glad.h>
#include <glfw3.h>

#include <chrono>
#include <vector>
#include "Shader.h"
#include <glm/glm.hpp>

#include "ParticleSystem2d.h"
#include "Configure.h"
#include <Logger.h>

namespace FluidSimulation
{
    namespace Lagrangian2d
    {
        // 拉格朗日法流体渲染器类
        // 负责将粒子系统可视化
        class Renderer
        {
        public:
            Renderer();

            int32_t init();                                // 初始化渲染器
            void draw(ParticleSystem2d& ps);               // 绘制粒子系统
            GLuint getRenderedTexture();                   // 获取渲染结果的纹理ID

        private:
            void drawPoints(ParticleSystem2d &ps);         // 原始彩色粒子渲染
            void drawMetaballs(ParticleSystem2d &ps);      // Stage 3 白底 metaball 渲染
            void drawScreenSpaceFluid(ParticleSystem2d &ps); // Stage 6 屏幕空间流体渲染
            void drawFullscreen();                         // 绘制全屏三角形

        private:
            Glb::Shader *shader = nullptr;                 // 粒子着色器
            Glb::Shader *fieldShader = nullptr;            // metaball 密度场着色器
            Glb::Shader *blurShader = nullptr;             // 可分离高斯模糊着色器
            Glb::Shader *compositeShader = nullptr;        // 旧 metaball 法线/高光合成着色器
            Glb::Shader *fluidCompositeShader = nullptr;   // 屏幕空间流体合成着色器（折射/菲涅尔/环境反射）
            Glb::Shader *backgroundShader = nullptr;       // 2D 背景（网格/容器边框）着色器

            GLuint VAO = 0;                                // 粒子顶点数组对象
            GLuint positionVBO = 0;                        // 位置顶点缓冲对象
            GLuint densityVBO = 0;                         // 密度顶点缓冲对象（保留）
            GLuint fullscreenVAO = 0;                      // 全屏三角形空 VAO

            GLuint FBO = 0;                                // 最终输出帧缓冲
            GLuint textureID = 0;                          // 最终输出纹理ID
            GLuint RBO = 0;                                // 最终输出渲染缓冲
            GLuint fieldFBO[2] = { 0, 0 };                 // 密度场 ping-pong FBO
            GLuint fieldTex[2] = { 0, 0 };                 // 密度场 RGBA16F 纹理
            GLuint bgTex = 0;                              // 背景纹理（供水面折射采样）

            size_t particleNum = 0;                        // 粒子数量
        };
    }
}

#endif
