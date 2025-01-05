#include "Lagrangian2dComponent.h"

namespace FluidSimulation
{
    namespace Lagrangian2d
    {
        // 关闭组件,释放资源
        void Lagrangian2dComponent::shutDown()
        {
            delete renderer, solver, ps;
            renderer = NULL;
            solver = NULL;
            ps = NULL;
        }

        // 初始化组件
        void Lagrangian2dComponent::init()
        {
            // 如果已经初始化过,先释放资源
            if (renderer != NULL || solver != NULL || ps != NULL)
            {
                shutDown();
            }

            // 清空计时器
            Glb::Timer::getInstance().clear();

            // 初始化渲染器
            renderer = new Renderer();
            renderer->init();

            // 初始化粒子系统
            ps = new ParticleSystem2d();
            // 设置容器大小
            ps->setContainerSize(glm::vec2(-1.0f, -1.0f), glm::vec2(1.0f, 1.0f));

            // 添加流体块
            for (int i = 0; i < Lagrangian2dPara::fluidBlocks.size(); i++) {
                ps->addFluidBlock(Lagrangian2dPara::fluidBlocks[i].lowerCorner, 
                    Lagrangian2dPara::fluidBlocks[i].upperCorner, 
                    Lagrangian2dPara::fluidBlocks[i].initVel, 
                    Lagrangian2dPara::fluidBlocks[i].particleSpace);
            }

            // 更新粒子块信息
            ps->updateBlockInfo();

            // 记录初始化日志
            Glb::Logger::getInstance().addLog("2d Particle System initialized. particle num: " + std::to_string(ps->particles.size()));

            // 创建求解器
            solver = new Solver(*ps);
        }

        // 执行一步模拟
        void Lagrangian2dComponent::simulate()
        {
            // 执行多个子步骤
            for (int i = 0; i < Lagrangian2dPara::substep; i++)
            {
                // 更新粒子块信息
                ps->updateBlockInfo();
                // 求解流体方程
                solver->solve();
            }
        }

        // 获取渲染结果的纹理ID
        GLuint Lagrangian2dComponent::getRenderedTexture()
        {
            // 绘制粒子系统
            renderer->draw(*ps);
            // 返回渲染的纹理
            return renderer->getRenderedTexture();
        }
    }
}
