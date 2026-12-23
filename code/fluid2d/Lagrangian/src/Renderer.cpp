#include "Lagrangian/include/Renderer.h"

#include <iostream>
#include <fstream>
#include "Configure.h"

// 2D 拉格朗日渲染器：
//   renderMode == 0：原始彩色粒子（便于观察粒子层面的密度/速度场）；
//   renderMode == 1：屏幕空间 metaball 流体（Stage 3 版本，白底 + 单轮模糊 + Phong 高光）；
//   renderMode == 2：屏幕空间流体（Stage 6 版本，深灰网格背景 + 4 轮模糊 + 折射/菲涅尔/环境反射）。

namespace FluidSimulation
{

    namespace Lagrangian2d
    {

        Renderer::Renderer()
        {
        }

        // 初始化渲染器
        int32_t Renderer::init()
        {
            extern std::string shaderPath;

            // 原始粒子着色器
            std::string particleVertShaderPath = shaderPath + "/DrawParticles2d.vert";
            std::string particleFragShaderPath = shaderPath + "/DrawParticles2d.frag";
            shader = new Glb::Shader();
            shader->buildFromFile(particleVertShaderPath, particleFragShaderPath);

            // metaball 管线着色器
            fieldShader = new Glb::Shader();
            fieldShader->buildFromFile(shaderPath + "/MetaballField2d.vert",
                                        shaderPath + "/MetaballField2d.frag");
            blurShader = new Glb::Shader();
            blurShader->buildFromFile(shaderPath + "/FullscreenQuad.vert",
                                      shaderPath + "/MetaballBlur2d.frag");
            compositeShader = new Glb::Shader();
            compositeShader->buildFromFile(shaderPath + "/FullscreenQuad.vert",
                                           shaderPath + "/MetaballComposite2d.frag");
            fluidCompositeShader = new Glb::Shader();
            fluidCompositeShader->buildFromFile(shaderPath + "/FullscreenQuad.vert",
                                                shaderPath + "/Fluid2dComposite.frag");
            backgroundShader = new Glb::Shader();
            backgroundShader->buildFromFile(shaderPath + "/FullscreenQuad.vert",
                                            shaderPath + "/Fluid2dBackground.frag");

            // 生成粒子 VAO / VBO
            glGenVertexArrays(1, &VAO);
            glGenBuffers(1, &positionVBO);
            glGenBuffers(1, &densityVBO);
            glGenVertexArrays(1, &fullscreenVAO);

            // 最终输出 FBO（ImGui 直接显示该纹理）
            glGenFramebuffers(1, &FBO);
            glBindFramebuffer(GL_FRAMEBUFFER, FBO);

            glGenTextures(1, &textureID);
            glBindTexture(GL_TEXTURE_2D, textureID);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, imageWidth, imageHeight, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
            glBindTexture(GL_TEXTURE_2D, 0);

            glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, textureID, 0);

            glGenRenderbuffers(1, &RBO);
            glBindRenderbuffer(GL_RENDERBUFFER, RBO);
            glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, imageWidth, imageHeight);
            glBindRenderbuffer(GL_RENDERBUFFER, 0);
            glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, RBO);
            if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
                Glb::Logger::getInstance().addLog("Error: 2D final framebuffer is not complete!");
            glBindFramebuffer(GL_FRAMEBUFFER, 0);

            // metaball 密度场 ping-pong FBO（RGBA16F，线性过滤用于模糊）
            glGenFramebuffers(2, fieldFBO);
            glGenTextures(2, fieldTex);
            for (int i = 0; i < 2; i++)
            {
                glBindTexture(GL_TEXTURE_2D, fieldTex[i]);
                glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, imageWidth, imageHeight, 0,
                             GL_RGBA, GL_FLOAT, NULL);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
                glBindTexture(GL_TEXTURE_2D, 0);

                glBindFramebuffer(GL_FRAMEBUFFER, fieldFBO[i]);
                glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, fieldTex[i], 0);
                if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
                    Glb::Logger::getInstance().addLog("Error: 2D metaball framebuffer is not complete!");
            }
            glBindFramebuffer(GL_FRAMEBUFFER, 0);

            // 背景纹理：先渲染背景（网格 + 容器边框），再复制到该纹理供折射采样
            glGenTextures(1, &bgTex);
            glBindTexture(GL_TEXTURE_2D, bgTex);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, imageWidth, imageHeight, 0,
                         GL_RGBA, GL_UNSIGNED_BYTE, NULL);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
            glBindTexture(GL_TEXTURE_2D, 0);

            // 设置视口大小
            glViewport(0, 0, imageWidth, imageHeight);

            return 0;
        }

        // 绘制全屏三角形（顶点由 gl_VertexID 在 shader 中生成，无需 VBO）
        void Renderer::drawFullscreen()
        {
            glBindVertexArray(fullscreenVAO);
            glDrawArrays(GL_TRIANGLES, 0, 3);
            glBindVertexArray(0);
        }

        // 原始彩色粒子渲染
        void Renderer::drawPoints(ParticleSystem2d &ps)
        {
            glBindFramebuffer(GL_FRAMEBUFFER, FBO);
            glViewport(0, 0, imageWidth, imageHeight);
            glDisable(GL_BLEND);
            glClearColor(1.0f, 1.0f, 1.0f, 1.0f);
            glEnable(GL_DEPTH_TEST);
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

            glBindVertexArray(VAO);
            shader->use();
            shader->setFloat("scale", ps.scale);
            glEnable(GL_PROGRAM_POINT_SIZE);
            glDrawArrays(GL_POINTS, 0, particleNum);
            glBindVertexArray(0);
            glBindFramebuffer(GL_FRAMEBUFFER, 0);
        }

        // Stage 3 白底 metaball 渲染：密度场 → 单轮高斯模糊 → 等值面/法线/Phong 高光合成
        void Renderer::drawMetaballs(ParticleSystem2d &ps)
        {
            // 1) 粒子光栅化到密度场：加法混合的圆形软核
            glBindFramebuffer(GL_FRAMEBUFFER, fieldFBO[0]);
            glViewport(0, 0, imageWidth, imageHeight);
            glDisable(GL_DEPTH_TEST);
            glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
            glClear(GL_COLOR_BUFFER_BIT);

            glEnable(GL_BLEND);
            glBlendFunc(GL_ONE, GL_ONE);
            glEnable(GL_PROGRAM_POINT_SIZE);
            glBindVertexArray(VAO);
            fieldShader->use();
            fieldShader->setFloat("scale", ps.scale);
            fieldShader->setFloat("pointSize", 19.0f);
            glDrawArrays(GL_POINTS, 0, particleNum);
            glBindVertexArray(0);
            glDisable(GL_BLEND);
            glDisable(GL_PROGRAM_POINT_SIZE);

            // 2) 可分离高斯模糊：水平方向
            glBindFramebuffer(GL_FRAMEBUFFER, fieldFBO[1]);
            glViewport(0, 0, imageWidth, imageHeight);
            glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
            glClear(GL_COLOR_BUFFER_BIT);
            blurShader->use();
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, fieldTex[0]);
            blurShader->setInt("field", 0);
            blurShader->setVec2("direction", glm::vec2(1.0f, 0.0f));
            drawFullscreen();

            // 3) 垂直方向
            glBindFramebuffer(GL_FRAMEBUFFER, fieldFBO[0]);
            glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
            glClear(GL_COLOR_BUFFER_BIT);
            glBindTexture(GL_TEXTURE_2D, fieldTex[1]);
            blurShader->setVec2("direction", glm::vec2(0.0f, 1.0f));
            drawFullscreen();

            // 4) 合成到最终纹理：白底 + 阈值等值面 + 密度配色 + 梯度法线高光
            glBindFramebuffer(GL_FRAMEBUFFER, FBO);
            glViewport(0, 0, imageWidth, imageHeight);
            glDisable(GL_DEPTH_TEST);
            glClearColor(1.0f, 1.0f, 1.0f, 1.0f);
            glClear(GL_COLOR_BUFFER_BIT);

            compositeShader->use();
            glBindTexture(GL_TEXTURE_2D, fieldTex[0]);
            compositeShader->setInt("field", 0);
            compositeShader->setFloat("texelSize", 1.0f / (float)imageWidth);
            drawFullscreen();
            compositeShader->unUse();

            glBindTexture(GL_TEXTURE_2D, 0);
            glBindFramebuffer(GL_FRAMEBUFFER, 0);
        }

        // Stage 6 屏幕空间流体：背景 → 密度场 → 4 轮模糊 → 等值面/法线/折射/高光合成
        void Renderer::drawScreenSpaceFluid(ParticleSystem2d &ps)
        {
            // 0) 先画背景（网格 + 容器边框），并复制到 bgTex 供折射采样
            glBindFramebuffer(GL_FRAMEBUFFER, FBO);
            glViewport(0, 0, imageWidth, imageHeight);
            glDisable(GL_DEPTH_TEST);
            glClearColor(0.18f, 0.20f, 0.23f, 1.0f);
            glClear(GL_COLOR_BUFFER_BIT);
            backgroundShader->use();
            drawFullscreen();
            backgroundShader->unUse();

            glReadBuffer(GL_COLOR_ATTACHMENT0);
            glBindTexture(GL_TEXTURE_2D, bgTex);
            glCopyTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 0, 0, imageWidth, imageHeight);
            glBindTexture(GL_TEXTURE_2D, 0);

            // 1) 粒子光栅化到密度场：加法混合的圆形软核
            glBindFramebuffer(GL_FRAMEBUFFER, fieldFBO[0]);
            glViewport(0, 0, imageWidth, imageHeight);
            glDisable(GL_DEPTH_TEST);
            glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
            glClear(GL_COLOR_BUFFER_BIT);

            glEnable(GL_BLEND);
            glBlendFunc(GL_ONE, GL_ONE);
            glEnable(GL_PROGRAM_POINT_SIZE);
            glBindVertexArray(VAO);
            fieldShader->use();
            fieldShader->setFloat("scale", ps.scale);
            fieldShader->setFloat("pointSize", 19.0f);
            glDrawArrays(GL_POINTS, 0, particleNum);
            glBindVertexArray(0);
            glDisable(GL_BLEND);
            glDisable(GL_PROGRAM_POINT_SIZE);

            // 2) 可分离高斯模糊：4 轮（与 3D Stage 5 一致，进一步平滑水面）
            glViewport(0, 0, imageWidth, imageHeight);
            glDisable(GL_DEPTH_TEST);
            blurShader->use();
            blurShader->setInt("field", 0);
            for (int pass = 0; pass < 4; pass++)
            {
                glBindFramebuffer(GL_FRAMEBUFFER, fieldFBO[1]);
                glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
                glClear(GL_COLOR_BUFFER_BIT);
                glActiveTexture(GL_TEXTURE0);
                glBindTexture(GL_TEXTURE_2D, fieldTex[0]);
                blurShader->setVec2("direction", glm::vec2(1.0f, 0.0f));
                drawFullscreen();

                glBindFramebuffer(GL_FRAMEBUFFER, fieldFBO[0]);
                glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
                glClear(GL_COLOR_BUFFER_BIT);
                glBindTexture(GL_TEXTURE_2D, fieldTex[1]);
                blurShader->setVec2("direction", glm::vec2(0.0f, 1.0f));
                drawFullscreen();
            }
            blurShader->unUse();

            // 3) 合成到最终纹理：阈值等值面 + 密度配色 + 梯度法线 + 背景折射 + 菲涅尔/环境反射/高光
            glBindFramebuffer(GL_FRAMEBUFFER, FBO);
            glViewport(0, 0, imageWidth, imageHeight);
            glDisable(GL_DEPTH_TEST);
            glClearColor(0.18f, 0.20f, 0.23f, 1.0f);
            glClear(GL_COLOR_BUFFER_BIT);

            fluidCompositeShader->use();
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, fieldTex[0]);
            glActiveTexture(GL_TEXTURE1);
            glBindTexture(GL_TEXTURE_2D, bgTex);
            fluidCompositeShader->setInt("field", 0);
            fluidCompositeShader->setInt("background", 1);
            fluidCompositeShader->setFloat("texelSize", 1.0f / (float)imageWidth);
            drawFullscreen();
            fluidCompositeShader->unUse();

            glActiveTexture(GL_TEXTURE1);
            glBindTexture(GL_TEXTURE_2D, 0);
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, 0);
            glBindFramebuffer(GL_FRAMEBUFFER, 0);
        }

        // 绘制粒子系统
        void Renderer::draw(ParticleSystem2d& ps)
        {
            // 上传粒子数据，并设置属性指针
            glBindVertexArray(VAO);
            glBindBuffer(GL_ARRAY_BUFFER, positionVBO);
            glBufferData(GL_ARRAY_BUFFER, ps.particles.size() * sizeof(ParticleInfo2d),
                         ps.particles.data(), GL_DYNAMIC_DRAW);

            glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(ParticleInfo2d),
                                  (void*)offsetof(ParticleInfo2d, position));
            glEnableVertexAttribArray(0);

            glVertexAttribPointer(1, 1, GL_FLOAT, GL_FALSE, sizeof(ParticleInfo2d),
                                  (void*)offsetof(ParticleInfo2d, density));
            glEnableVertexAttribArray(1);
            glBindVertexArray(0);

            particleNum = ps.particles.size();

            if (Lagrangian2dPara::renderMode == 2)
                drawScreenSpaceFluid(ps);
            else if (Lagrangian2dPara::renderMode == 1)
                drawMetaballs(ps);
            else
                drawPoints(ps);
        }

        // 获取渲染结果的纹理ID
        GLuint Renderer::getRenderedTexture()
        {
            return textureID;
        }
    }

}
