#include "Lagrangian3dComponent.h"

namespace FluidSimulation
{
    namespace Lagrangian3d
    {

        void Lagrangian3dComponent::shutDown()
        {
            // 释放所有组件资源
            delete renderer, solver, ps;
            renderer = NULL;
            solver = NULL;
            ps = NULL;
        }

        void Lagrangian3dComponent::init()
        {
            // 如果组件已存在则先释放
            if (renderer != NULL || solver != NULL || ps != NULL)
            {
                shutDown();
            }
            // 重置计时器
            Glb::Timer::getInstance().clear();

            // 初始化渲染器
            renderer = new Renderer();
            renderer->init();

            // 创建粒子系统并设置容器
            ps = new ParticleSystem3d();
            ps->setContainerSize(glm::vec3(0.0, 0.0, 0.0), glm::vec3(1, 1, 1));
            
            // 添加流体块
            for (int i = 0; i < Lagrangian3dPara::fluidBlocks.size(); i++) {
                ps->addFluidBlock(Lagrangian3dPara::fluidBlocks[i].lowerCorner, 
                                Lagrangian3dPara::fluidBlocks[i].upperCorner,
                                Lagrangian3dPara::fluidBlocks[i].initVel, 
                                Lagrangian3dPara::fluidBlocks[i].particleSpace);
            }

            // 更新空间划分并记录日志
            ps->updateBlockInfo();
            Glb::Logger::getInstance().addLog("3d Particle System initialized. particle num: " + std::to_string(ps->particles.size()));

            // 创建求解器
            solver = new Solver(*ps);
        }

        void Lagrangian3dComponent::simulate()
        {
            // 执行多步模拟
            for (int i = 0; i < Lagrangian3dPara::substep; i++)
            {
                ps->updateBlockInfo();  // 更新空间划分
                solver->solve();        // 求解一步
            }
        }

        GLuint Lagrangian3dComponent::getRenderedTexture()
        {
            // 绘制场景并返回渲染结果
            renderer->draw(*ps);
            return renderer->getRenderedTexture();
        }
    }
}
