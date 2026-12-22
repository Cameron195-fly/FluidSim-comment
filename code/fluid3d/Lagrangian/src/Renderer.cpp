#include "fluid3d/Lagrangian/include/Renderer.h"

namespace FluidSimulation
{
    namespace Lagrangian3d
    {
        void Renderer::init()
        {
            container = new Glb::Container();
            container->resetSize(1, 1, 1);
            container->init();

            // 点精灵 / 球体 / 屏幕空间流体着色器
            shader = new Glb::Shader();
            shader->buildFromFile(shaderPath + "/DrawParticles3d.vert",
                                  shaderPath + "/DrawParticles3d.frag");

            sphereShader = new Glb::Shader();
            sphereShader->buildFromFile(shaderPath + "/DrawSpheres3d.vert",
                                        shaderPath + "/DrawSpheres3d.frag");

            fluidSplatShader = new Glb::Shader();
            fluidSplatShader->buildFromFile(shaderPath + "/Fluid3dSplat.vert",
                                            shaderPath + "/Fluid3dSplat.frag");
            fluidBlurShader = new Glb::Shader();
            fluidBlurShader->buildFromFile(shaderPath + "/FullscreenQuad.vert",
                                           shaderPath + "/Fluid3dBlur.frag");
            fluidCompositeShader = new Glb::Shader();
            fluidCompositeShader->buildFromFile(shaderPath + "/FullscreenQuad.vert",
                                                shaderPath + "/Fluid3dComposite.frag");

            // 最终输出 FBO
            glGenFramebuffers(1, &FBO);
            glBindFramebuffer(GL_FRAMEBUFFER, FBO);

            glGenTextures(1, &textureID);
            glBindTexture(GL_TEXTURE_2D, textureID);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, imageWidth, imageHeight, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
            glBindTexture(GL_TEXTURE_2D, 0);
            glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, textureID, 0);

            glGenRenderbuffers(1, &RBO);
            glBindRenderbuffer(GL_RENDERBUFFER, RBO);
            glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, imageWidth, imageHeight);
            glBindRenderbuffer(GL_RENDERBUFFER, 0);
            glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, RBO);
            if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
                Glb::Logger::getInstance().addLog("Error: 3D final framebuffer is not complete!");
            glBindFramebuffer(GL_FRAMEBUFFER, 0);

            // 屏幕空间流体：RGBA16F 存储 (密度, 法线*权重)
            glGenFramebuffers(2, fluidFBO);
            glGenTextures(2, fluidTex);
            for (int i = 0; i < 2; i++)
            {
                glBindTexture(GL_TEXTURE_2D, fluidTex[i]);
                glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, imageWidth, imageHeight, 0,
                             GL_RGBA, GL_FLOAT, NULL);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
                glBindTexture(GL_TEXTURE_2D, 0);

                glBindFramebuffer(GL_FRAMEBUFFER, fluidFBO[i]);
                glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, fluidTex[i], 0);
                if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
                    Glb::Logger::getInstance().addLog("Error: 3D fluid framebuffer is not complete!");
            }
            glBindFramebuffer(GL_FRAMEBUFFER, 0);

            // 屏幕空间流体需要深度缓冲，用于只保留最靠近相机的粒子表面
            glGenRenderbuffers(1, &fluidDepth);
            glBindRenderbuffer(GL_RENDERBUFFER, fluidDepth);
            glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, imageWidth, imageHeight);
            glBindRenderbuffer(GL_RENDERBUFFER, 0);
            glBindFramebuffer(GL_FRAMEBUFFER, fluidFBO[0]);
            glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, fluidDepth);
            glBindFramebuffer(GL_FRAMEBUFFER, 0);

            // 背景纹理：用于让水面对容器/背景产生折射
            glGenTextures(1, &bgTex);
            glBindTexture(GL_TEXTURE_2D, bgTex);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, imageWidth, imageHeight, 0,
                         GL_RGBA, GL_UNSIGNED_BYTE, NULL);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
            glBindTexture(GL_TEXTURE_2D, 0);

            glGenVertexArrays(1, &fullscreenVAO);
            glGenBuffers(1, &VBO);
            MakeVertexArrays();

            glEnable(GL_MULTISAMPLE);
            glViewport(0, 0, imageWidth, imageHeight);
        }

        void Renderer::MakeVertexArrays()
        {
            glGenVertexArrays(1, &VAO);
            glBindVertexArray(VAO);
            glBindBuffer(GL_ARRAY_BUFFER, VBO);
            glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(particle3d), (void *)offsetof(particle3d, position));
            glEnableVertexAttribArray(0);
            glVertexAttribPointer(1, 1, GL_FLOAT, GL_FALSE, sizeof(particle3d), (void *)offsetof(particle3d, density));
            glEnableVertexAttribArray(1);
            glBindVertexArray(0);
        }

        void Renderer::drawFullscreen()
        {
            glBindVertexArray(fullscreenVAO);
            glDrawArrays(GL_TRIANGLES, 0, 3);
            glBindVertexArray(0);
        }

        // 屏幕空间流体：粒子 splat 到密度+法线 buffer，模糊后与背景做折射合成。
        void Renderer::drawScreenSpaceFluid(ParticleSystem3d &ps)
        {
            // 1) 先画背景（容器线框），并复制到 bgTex 供折射采样
            glBindFramebuffer(GL_FRAMEBUFFER, FBO);
            glViewport(0, 0, imageWidth, imageHeight);
            glClearColor(0.18f, 0.20f, 0.23f, 1.0f);
            glEnable(GL_DEPTH_TEST);
            glDepthFunc(GL_LEQUAL);
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
            container->draw();

            glReadBuffer(GL_COLOR_ATTACHMENT0);
            glBindTexture(GL_TEXTURE_2D, bgTex);
            glCopyTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 0, 0, imageWidth, imageHeight);

            // 2) 粒子 splat：R=密度，GBA=法线*权重，加法混合
            glBindFramebuffer(GL_FRAMEBUFFER, fluidFBO[0]);
            glViewport(0, 0, imageWidth, imageHeight);
            glDisable(GL_DEPTH_TEST);
            glDisable(GL_BLEND);
            glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
            glClear(GL_COLOR_BUFFER_BIT);

            glEnable(GL_BLEND);
            glBlendFunc(GL_ONE, GL_ONE);
            glEnable(GL_PROGRAM_POINT_SIZE);
            fluidSplatShader->use();
            fluidSplatShader->setMat4("view", Glb::Camera::getInstance().GetView());
            fluidSplatShader->setMat4("projection", Glb::Camera::getInstance().GetProjection());
            fluidSplatShader->setFloat("scale", ps.scale);
            fluidSplatShader->setFloat("pointSize", 18.0f);
            glBindVertexArray(VAO);
            glDrawArrays(GL_POINTS, 0, particleNum);
            glBindVertexArray(0);
            glDisable(GL_BLEND);
            glDisable(GL_DEPTH_TEST);
            glDisable(GL_PROGRAM_POINT_SIZE);
            fluidSplatShader->unUse();

            // 3) 可分离高斯模糊：两轮，进一步平滑水面
            glViewport(0, 0, imageWidth, imageHeight);
            glDisable(GL_DEPTH_TEST);
            fluidBlurShader->use();
            fluidBlurShader->setInt("field", 0);
            for (int pass = 0; pass < 4; pass++)
            {
                glBindFramebuffer(GL_FRAMEBUFFER, fluidFBO[1]);
                glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
                glClear(GL_COLOR_BUFFER_BIT);
                glActiveTexture(GL_TEXTURE0);
                glBindTexture(GL_TEXTURE_2D, fluidTex[0]);
                fluidBlurShader->setVec2("direction", glm::vec2(1.0f, 0.0f));
                drawFullscreen();

                glBindFramebuffer(GL_FRAMEBUFFER, fluidFBO[0]);
                glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
                glClear(GL_COLOR_BUFFER_BIT);
                glBindTexture(GL_TEXTURE_2D, fluidTex[1]);
                fluidBlurShader->setVec2("direction", glm::vec2(0.0f, 1.0f));
                drawFullscreen();
            }
            fluidBlurShader->unUse();

            // 4) 合成到最终 FBO：折射采样 bgTex + 菲涅尔/高光
            glBindFramebuffer(GL_FRAMEBUFFER, FBO);
            glViewport(0, 0, imageWidth, imageHeight);
            glDisable(GL_DEPTH_TEST);
            glDisable(GL_BLEND);
            glDepthMask(GL_FALSE);

            fluidCompositeShader->use();
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, fluidTex[0]);
            glActiveTexture(GL_TEXTURE1);
            glBindTexture(GL_TEXTURE_2D, bgTex);
            fluidCompositeShader->setInt("fluid", 0);
            fluidCompositeShader->setInt("background", 1);
            fluidCompositeShader->setFloat("texelSize", 1.0f / (float)imageWidth);
            drawFullscreen();
            fluidCompositeShader->unUse();

            glDepthMask(GL_TRUE);
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, 0);
            glBindFramebuffer(GL_FRAMEBUFFER, 0);
        }

        void Renderer::draw(ParticleSystem3d &ps)
        {
            glBindBuffer(GL_ARRAY_BUFFER, VBO);
            glBufferData(GL_ARRAY_BUFFER, ps.particles.size() * sizeof(particle3d), ps.particles.data(), GL_DYNAMIC_DRAW);
            particleNum = (int32_t)ps.particles.size();

            if (Lagrangian3dPara::renderMode == 2)
            {
                drawScreenSpaceFluid(ps);
                return;
            }

            glBindFramebuffer(GL_FRAMEBUFFER, FBO);
            glViewport(0, 0, imageWidth, imageHeight);
            glClearColor(0.18f, 0.20f, 0.23f, 1.0f);
            glEnable(GL_DEPTH_TEST);
            glDepthFunc(GL_LEQUAL);
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
            glEnable(GL_PROGRAM_POINT_SIZE);

            Glb::Shader *activeShader = (Lagrangian3dPara::renderMode == 1) ? sphereShader : shader;
            activeShader->use();
            activeShader->setMat4("view", Glb::Camera::getInstance().GetView());
            activeShader->setMat4("projection", Glb::Camera::getInstance().GetProjection());
            activeShader->setFloat("scale", ps.scale);
            if (Lagrangian3dPara::renderMode == 1)
                activeShader->setFloat("pointSize", 8.0f);

            glBindVertexArray(VAO);
            glDrawArrays(GL_POINTS, 0, particleNum);
            activeShader->unUse();

            container->draw();

            glBindFramebuffer(GL_FRAMEBUFFER, 0);
        }

        GLuint Renderer::getRenderedTexture()
        {
            return textureID;
        }
    }
}
