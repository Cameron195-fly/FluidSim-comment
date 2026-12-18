/**
 * Solver.cpp: 2D拉格朗日流体求解器实现文件
 *
 * 采用 SPH（Smoothed Particle Hydrodynamics，光滑粒子流体动力学）方法
 * 求解粒子流体，并在求解器中实现粒子的生成与消亡，
 * 从而搭建出"向上喷出的喷泉"场景。
 *
 * 每一步 solve() 的计算流程（与实验 PPT 中的算法步骤一一对应）：
 *   1. emitParticles()        粒子生成：在喷口按发射速率生成粒子
 *   2. computeDensity()       用 poly6 核函数计算粒子密度
 *   3. computeAcceleration()  由密度算压强，再算压强梯度力、粘性力与重力
 *   4. integrate()            显式欧拉积分更新速度与位置
 *   5. handleBoundary()       容器边界碰撞检测（速度衰减反弹）
 *   6. removeDeadParticles()  粒子消亡：删除跑出容器的粒子，
 *                             并在粒子数超过上限时回收水池底部的粒子
 */

#include "Lagrangian/include/Solver.h"
#include "Global.h"

#include <iostream>
#include <algorithm>
#include <cmath>

namespace FluidSimulation
{

    namespace Lagrangian2d
    {
        // ==================== SPH 核函数（二维） ====================
        static const float PI_F = 3.14159265358979f;

        // poly6 核函数：用于计算密度
        // W(r) = 4 / (π h^8) * (h^2 - r^2)^3 ,  0 <= r < h
        static inline float kernelPoly6(float r2, float h2)
        {
            if (r2 >= h2)
                return 0.0f;
            float d = h2 - r2;
            float h8 = h2 * h2 * h2 * h2;
            return 4.0f / (PI_F * h8) * d * d * d;
        }

        // spiky 核函数的梯度（只取标量大小）：用于计算压强梯度
        // dW/dr = -30 / (π h^5) * (h - r)^2 ,  0 <= r < h
        static inline float kernelSpikyGrad(float r, float h)
        {
            if (r <= 1e-8f || r >= h)
                return 0.0f;
            float d = h - r;
            float h5 = h * h * h * h * h;
            return -30.0f / (PI_F * h5) * d * d;
        }

        // 粘性核函数的拉普拉斯算子：用于计算粘性力（速度阻尼）
        // lapW(r) = 40 / (π h^5) * (h - r) ,  0 <= r < h
        static inline float kernelViscLap(float r, float h)
        {
            if (r >= h)
                return 0.0f;
            float h5 = h * h * h * h * h;
            return 40.0f / (PI_F * h5) * (h - r);
        }

        /**
         * 构造函数，保存对粒子系统的引用
         * @param ps 粒子系统引用
         */
        Solver::Solver(ParticleSystem2d &ps) : mPs(ps)
        {
        }

        /**
         * 求解流体方程：实现一步粒子流体的仿真计算
         */
        void Solver::solve()
        {
            // 1. 粒子生成（喷泉发射器）
            emitParticles();

            // 2. 计算密度
            computeDensity();

            // 3. 计算压强、压强梯度力、粘性力与重力产生的加速度
            computeAcceleration();

            // 4. 更新速度与位置（内部包含 5. 边界处理 与 块 id 更新）
            integrate();

            // 6. 粒子消亡（删除跑出容器的粒子；数量超上限时回收水池底部的粒子）
            removeDeadParticles();
        }

        /**
         * 取出粒子所属块的第 k 个邻域块中的粒子下标区间
         * k = 0..8 依次对应 (dx, dy) = (-1,-1) (-1,0) (-1,1) (0,-1) ... (1,1)
         * 利用 ParticleSystem2d 中的 blockExtens 实现 O(1) 的邻域访问
         */
        glm::uvec2 Solver::getNeighborRange(uint32_t blockId, int32_t k)
        {
            const int32_t blockNumX = (int32_t)mPs.blockNum.x;
            const int32_t blockNumY = (int32_t)mPs.blockNum.y;

            int32_t c = (int32_t)(blockId % mPs.blockNum.x) + (k % 3) - 1;
            int32_t r = (int32_t)(blockId / mPs.blockNum.x) + (k / 3) - 1;

            // 越界的邻域块直接跳过（保证不访问不存在的块）
            if (c < 0 || c >= blockNumX || r < 0 || r >= blockNumY)
                return glm::uvec2(0, 0);

            return mPs.blockExtens[r * blockNumX + c];
        }

        /**
         * 粒子生成：喷泉发射器
         * 根据发射速率 rate，每一步在喷口位置生成若干粒子，
         * 速度方向为竖直向上（带少量随机散布），从而形成喷泉水流。
         */
        void Solver::emitParticles()
        {
            const Lagrangian2dPara::FountainSource &fountain = Lagrangian2dPara::fountain;
            if (!fountain.enable)
                return;

            // 用累加器把"每秒发射数"离散成"每步发射数"，
            // 这样即使 dt 很小也能保证平均发射速率正确
            mEmitAccumulator += fountain.rate * Lagrangian2dPara::dt;
            int32_t emitNum = (int32_t)mEmitAccumulator;
            if (emitNum <= 0)
                return;
            mEmitAccumulator -= (float)emitNum;

            // 喷口参数与流体块一样需要乘以 scale（见 ParticleSystem2d::addFluidBlock）
            const float scale = Lagrangian2dPara::scale;
            const glm::vec2 origin = fountain.position * scale;
            const float width = fountain.width * scale;

            for (int32_t i = 0; i < emitNum; i++)
            {
                ParticleInfo2d p;

                // 在喷口宽度范围内随机选取出生位置
                float offsetX = (mRandom.GetUniformRandom() - 0.5f) * width;
                p.position = origin + glm::vec2(offsetX, mRandom.GetUniformRandom() * width * 0.5f);

                // 竖直向上喷出，角度带随机散布
                float angle = (mRandom.GetUniformRandom() - 0.5f) * fountain.spread;
                glm::vec2 dir(std::sin(angle), std::cos(angle));
                float speed = fountain.speed * (0.9f + 0.2f * mRandom.GetUniformRandom());
                p.velocity = dir * speed;

                p.accleration = glm::vec2(0.0f);
                p.density = Lagrangian2dPara::density;
                p.pressure = 0.0f;
                p.pressDivDens2 = 0.0f;
                p.blockId = mPs.getBlockIdByPosition(p.position);

                // 喷口位置不合法（在容器外）时跳过
                if (p.blockId == (uint32_t)(-1))
                    continue;

                mPs.particles.push_back(p);
            }

            // 新粒子是追加在数组末尾的，破坏了"按 blockId 有序"的约定，
            // 因此重新排序一次并刷新各块中粒子的下标区间
            if (!mPs.particles.empty())
                mPs.updateBlockInfo();
        }

        /**
         * 计算密度：ρ_i = Σ_j m_j * W_poly6(|x_i - x_j|)
         * 只遍历粒子所在块及其 3x3 邻域块，块内的粒子下标连续，便于快速访问
         */
        void Solver::computeDensity()
        {
            const float h2 = mPs.supportRadius * mPs.supportRadius;
            // 每个粒子代表的质量 m = ρ0 * 粒子面积，保证静止时 ρ ≈ ρ0
            const float mass = Lagrangian2dPara::density * mPs.particleVolume;
            const int32_t particleNum = (int32_t)mPs.particles.size();

            for (int32_t i = 0; i < particleNum; i++)
            {
                ParticleInfo2d &pi = mPs.particles[i];
                float density = 0.0f;

                for (int32_t k = 0; k < 9; k++)
                {
                    glm::uvec2 range = getNeighborRange(pi.blockId, k);
                    for (int32_t j = (int32_t)range.x; j < (int32_t)range.y; j++)
                    {
                        glm::vec2 delta = mPs.particles[j].position - pi.position;
                        float r2 = delta.x * delta.x + delta.y * delta.y;
                        // r2 = 0 时即为粒子自身的贡献
                        density += mass * kernelPoly6(r2, h2);
                    }
                }

                // 防止密度为 0 导致后续出现除零
                pi.density = (density > 1.0f) ? density : 1.0f;
            }
        }

        /**
         * 计算加速度：全局作用力（重力）+ 局部作用力（压强梯度力）
         *              + 速度阻尼（粘性力）
         * 压强使用线性状态方程（对 Tait 方程在 ρ0 附近的一阶近似）：
         *   p = k * (ρ - ρ0)
         * 这样 dp/dρ 恒等于 k，声速 c = sqrt(k) 与密度无关，
         * 时间步长 dt 的稳定性条件（CFL: c*dt < h）容易满足；
         * 若改用 Tait 方程 p = k/γ*ρ0*((ρ/ρ0)^γ - 1)，一旦被压缩，
         * dp/dρ 会随 ρ^6 迅速增大，很容易超出 CFL 条件而"炸开"
         * （实验中对两种状态方程做过对比，详见实验总结）。
         */
        void Solver::computeAcceleration()
        {
            const float h = mPs.supportRadius;
            const float h2 = h * h;
            const float mass = Lagrangian2dPara::density * mPs.particleVolume;
            const float restDensity = Lagrangian2dPara::density;
            const float stiffness = Lagrangian2dPara::stiffness;
            const float viscosity = Lagrangian2dPara::viscosity;
            const int32_t particleNum = (int32_t)mPs.particles.size();

            // 重力加速度：gravityY 表示"向下"的重力大小，因此 y 分量取负号
            const glm::vec2 gravity(Lagrangian2dPara::gravityX, -Lagrangian2dPara::gravityY);

            // 第一步：由密度计算压强，并预计算 p / ρ^2（压强梯度力中反复使用）
            for (int32_t i = 0; i < particleNum; i++)
            {
                ParticleInfo2d &pi = mPs.particles[i];
                // 线性状态方程：p = k * (rho - rho0)，
                // 只允许正压强（不产生负压，避免粒子被"吸"在一起导致拉伸不稳定）
                float delta = pi.density - restDensity;
                pi.pressure = (delta > 0.0f) ? stiffness * delta : 0.0f;
                pi.pressDivDens2 = pi.pressure / (pi.density * pi.density);
            }

            // 第二步：由压强梯度、粘性力与重力计算每个粒子的加速度
            for (int32_t i = 0; i < particleNum; i++)
            {
                ParticleInfo2d &pi = mPs.particles[i];
                glm::vec2 acceleration = gravity;

                for (int32_t k = 0; k < 9; k++)
                {
                    glm::uvec2 range = getNeighborRange(pi.blockId, k);
                    for (int32_t j = (int32_t)range.x; j < (int32_t)range.y; j++)
                    {
                        if (j == i)
                            continue;

                        const ParticleInfo2d &pj = mPs.particles[j];
                        glm::vec2 delta = pi.position - pj.position;
                        float r2 = delta.x * delta.x + delta.y * delta.y;
                        if (r2 >= h2 || r2 < 1e-12f)
                            continue;

                        float r = std::sqrt(r2);
                        glm::vec2 dir = delta / r;               // 由 j 指向 i 的单位向量

                        // 压强梯度力：a_i = -Σ m_j (p_i/ρ_i^2 + p_j/ρ_j^2) gradW
                        float gradW = kernelSpikyGrad(r, h);
                        acceleration -= mass * (pi.pressDivDens2 + pj.pressDivDens2) * gradW * dir;

                        // 粘性力（速度阻尼）：a_i = ν Σ m_j (v_j - v_i) / ρ_j * lapW
                        acceleration += viscosity * mass * (pj.velocity - pi.velocity) / pj.density * kernelViscLap(r, h);
                    }
                }

                pi.accleration = acceleration;
            }
        }

        /**
         * 更新速度与位置：显式欧拉积分
         *   v(t+dt) = v(t) + a * dt
         *   x(t+dt) = x(t) + v(t+dt) * dt
         * 同时对速度做上限截断，避免数值发散
         */
        void Solver::integrate()
        {
            const float dt = Lagrangian2dPara::dt;
            const float maxSpeed = Lagrangian2dPara::maxVelocity;
            const int32_t particleNum = (int32_t)mPs.particles.size();

            for (int32_t i = 0; i < particleNum; i++)
            {
                ParticleInfo2d &pi = mPs.particles[i];

                pi.velocity += pi.accleration * dt;

                float speed = glm::length(pi.velocity);
                if (speed > maxSpeed)
                    pi.velocity *= maxSpeed / speed;

                pi.position += pi.velocity * dt;
            }

            // 边界碰撞检测
            handleBoundary();

            // 位置变化后重新计算块 id，供下一步的 updateBlockInfo() 排序与邻域查找使用
            for (int32_t i = 0; i < particleNum; i++)
                mPs.particles[i].blockId = mPs.getBlockIdByPosition(mPs.particles[i].position);
        }

        /**
         * 边界碰撞检测：粒子撞到容器内壁时，沿法向的位置被夹回容器内，
         * 法向速度反向并按 velocityAttenuation 衰减，切向速度保留（滑移边界）
         */
        void Solver::handleBoundary()
        {
            const float eps = Lagrangian2dPara::eps;
            const float attenuation = Lagrangian2dPara::velocityAttenuation;
            const glm::vec2 lower = mPs.lowerBound;
            const glm::vec2 upper = mPs.upperBound;
            const int32_t particleNum = (int32_t)mPs.particles.size();

            for (int32_t i = 0; i < particleNum; i++)
            {
                ParticleInfo2d &pi = mPs.particles[i];

                if (pi.position.x < lower.x)
                {
                    pi.position.x = lower.x + eps;
                    if (pi.velocity.x < 0.0f)
                        pi.velocity.x = -pi.velocity.x * attenuation;
                }
                else if (pi.position.x > upper.x)
                {
                    pi.position.x = upper.x - eps;
                    if (pi.velocity.x > 0.0f)
                        pi.velocity.x = -pi.velocity.x * attenuation;
                }

                if (pi.position.y < lower.y)
                {
                    pi.position.y = lower.y + eps;
                    if (pi.velocity.y < 0.0f)
                        pi.velocity.y = -pi.velocity.y * attenuation;
                }
                else if (pi.position.y > upper.y)
                {
                    pi.position.y = upper.y - eps;
                    if (pi.velocity.y > 0.0f)
                        pi.velocity.y = -pi.velocity.y * attenuation;
                }
            }
        }

        /**
         * 粒子消亡
         * 1) 任何离开容器范围的粒子直接被删除（防御性处理，正常情况下不会发生）；
         * 2) 粒子总数超过上限 maxParticleNum 时，从水池最底部（y 最小）回收多余粒子，
         *    模拟喷泉的循环供水，这样"喷泉"可以一直喷下去、水池深度也保持不变。
         */
        void Solver::removeDeadParticles()
        {
            const Lagrangian2dPara::FountainSource &fountain = Lagrangian2dPara::fountain;
            const glm::vec2 lower = mPs.lowerBound;
            const glm::vec2 upper = mPs.upperBound;

            // 1) 找出需要删除的粒子（标号放在 mDeadFlags 里，避免在遍历时改动数组）
            mDeadFlags.assign(mPs.particles.size(), 0);

            for (size_t i = 0; i < mPs.particles.size(); i++)
            {
                const ParticleInfo2d &pi = mPs.particles[i];
                if ((pi.position.x < lower.x) || (pi.position.x > upper.x) ||
                    (pi.position.y < lower.y) || (pi.position.y > upper.y))
                    mDeadFlags[i] = 1;                                 // 跑出容器：删除
            }

            // 2) 统计仍然存活的粒子数，若超过上限则回收最底部（y 最小）的多余粒子
            int32_t aliveNum = 0;
            for (size_t i = 0; i < mPs.particles.size(); i++)
                if (!mDeadFlags[i])
                    aliveNum++;

            int32_t excess = aliveNum - fountain.maxParticleNum;
            if (excess > 0)
            {
                // 按高度排序，高处（水池上层）的粒子保留，底部粒子被回收
                std::vector<int32_t> order;
                order.reserve(aliveNum);
                for (size_t i = 0; i < mPs.particles.size(); i++)
                    if (!mDeadFlags[i])
                        order.push_back((int32_t)i);

                std::sort(order.begin(), order.end(),
                          [this](int32_t a, int32_t b)
                          {
                              return mPs.particles[a].position.y < mPs.particles[b].position.y;
                          });

                // 排序后最前面的就是水池最底部的粒子，回收它们不会影响可见的水柱
                for (int32_t k = 0; k < excess && k < (int32_t)order.size(); k++)
                    mDeadFlags[order[k]] = 1;
            }

            // 3) 就地压缩数组，把存活的粒子移到前面
            size_t writePos = 0;
            for (size_t i = 0; i < mPs.particles.size(); i++)
            {
                if (mDeadFlags[i])
                    continue;
                if (writePos != i)
                    mPs.particles[writePos] = mPs.particles[i];
                writePos++;
            }
            mPs.particles.resize(writePos);
        }
    }
}
