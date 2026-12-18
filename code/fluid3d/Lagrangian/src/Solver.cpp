/**
 * Solver.cpp: 3D拉格朗日流体求解器实现文件
 *
 * 采用 SPH（Smoothed Particle Hydrodynamics，光滑粒子流体动力学）方法
 * 求解粒子流体，并在求解器中实现粒子的生成与消亡，
 * 从而搭建出"向上喷出的三维喷泉"场景。
 *
 * 与 2D 版本的区别：
 *   1. 邻域从 3x3 = 9 个块扩展到 3x3x3 = 27 个块；
 *   2. 核函数换成三维形式（poly6 / spiky 梯度 / 粘性核拉普拉斯）；
 *   3. 容器坐标为 [0, 1]^3（setContainerSize 里统一乘以 scale）；
 *      相机以 +z 为屏幕竖直向上方向，所以喷泉沿 +z 喷出，
 *      重力加速度取 (0, 0, -gravityZ)，与 2D 里 gravityY 表示"向下重力大小"的约定一致；
 *   4. 粒子质量 m = ρ0 * 粒子体积 = 1000 * 0.02^3 = 0.008。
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

#include "fluid3d/Lagrangian/include/Solver.h"

#include <iostream>
#include <algorithm>
#include <cmath>

namespace FluidSimulation
{

    namespace Lagrangian3d
    {
        // ==================== SPH 核函数（三维） ====================
        static const float PI_F = 3.14159265358979f;

        // poly6 核函数：用于计算密度
        // W(r) = 315 / (64 π h^9) * (h^2 - r^2)^3 ,  0 <= r < h
        static inline float kernelPoly6(float r2, float h2)
        {
            if (r2 >= h2)
                return 0.0f;
            float d = h2 - r2;
            float h3 = h2 * std::sqrt(h2);          // h^3
            float h9 = h3 * h3 * h3;                // h^9
            return 315.0f / (64.0f * PI_F * h9) * d * d * d;
        }

        // spiky 核函数的梯度（只取标量大小）：用于计算压强梯度
        // dW/dr = -45 / (π h^6) * (h - r)^2 ,  0 <= r < h
        static inline float kernelSpikyGrad(float r, float h)
        {
            if (r <= 1e-8f || r >= h)
                return 0.0f;
            float d = h - r;
            float h6 = h * h * h * h * h * h;
            return -45.0f / (PI_F * h6) * d * d;
        }

        // 粘性核函数的拉普拉斯算子：用于计算粘性力（速度阻尼）
        // lapW(r) = 45 / (π h^6) * (h - r) ,  0 <= r < h
        static inline float kernelViscLap(float r, float h)
        {
            if (r >= h)
                return 0.0f;
            float h6 = h * h * h * h * h * h;
            return 45.0f / (PI_F * h6) * (h - r);
        }

        /**
         * 构造函数，保存对粒子系统的引用
         * @param ps 粒子系统引用
         */
        Solver::Solver(ParticleSystem3d &ps) : mPs(ps)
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
         * k = 0..26 依次对应 (dx, dy, dz) 的 3x3x3 组合，
         * 块的编号顺序由 ParticleSystem3d::getBlockIdByPosition() 决定：
         *   blockId = h * blockNum.x * blockNum.y + r * blockNum.x + c
         */
        glm::uvec2 Solver::getNeighborRange(uint32_t blockId, int32_t k)
        {
            const int32_t blockNumX = (int32_t)mPs.blockNum.x;
            const int32_t blockNumY = (int32_t)mPs.blockNum.y;
            const int32_t blockNumZ = (int32_t)mPs.blockNum.z;

            int32_t c = (int32_t)(blockId % mPs.blockNum.x) + (k % 3) - 1;
            int32_t r = (int32_t)((blockId / mPs.blockNum.x) % mPs.blockNum.y) + ((k / 3) % 3) - 1;
            int32_t h = (int32_t)(blockId / (mPs.blockNum.x * mPs.blockNum.y)) + (k / 9) - 1;

            // 越界的邻域块直接跳过（保证不访问不存在的块）
            if (c < 0 || c >= blockNumX || r < 0 || r >= blockNumY || h < 0 || h >= blockNumZ)
                return glm::uvec2(0, 0);

            return mPs.blockExtens[h * blockNumX * blockNumY + r * blockNumX + c];
        }

        /**
         * 粒子生成：喷泉发射器
         * 根据发射速率 rate，每一步在喷口圆盘内生成若干粒子，
         * 速度方向沿 -z（向上），带少量锥形散布，从而形成向上喷出的水柱。
         */
        void Solver::emitParticles()
        {
            const Lagrangian3dPara::FountainSource3d &fountain = Lagrangian3dPara::fountain;
            if (!fountain.enable)
                return;

            // 用累加器把"每秒发射数"离散成"每步发射数"
            mEmitAccumulator += fountain.rate * Lagrangian3dPara::dt;
            int32_t emitNum = (int32_t)mEmitAccumulator;
            if (emitNum <= 0)
                return;
            mEmitAccumulator -= (float)emitNum;

            // 喷口参数与流体块一样需要乘以 scale（见 ParticleSystem3d::addFluidBlock）
            const float scale = Lagrangian3dPara::scale;
            const glm::vec3 origin = fountain.position * scale;
            const float radius = fountain.radius * scale;

            for (int32_t i = 0; i < emitNum; i++)
            {
                particle3d p;

                // 在喷口圆盘内随机取点（极坐标 + sqrt 保证面积均匀）
                float phi = 2.0f * PI_F * mRandom.GetUniformRandom();
                float rr = radius * std::sqrt(mRandom.GetUniformRandom());
                p.position = origin + glm::vec3(rr * std::cos(phi), rr * std::sin(phi),
                                                (mRandom.GetUniformRandom() - 0.5f) * radius * 0.5f);

                // 主方向为 -z（向上），绕 z 轴随机方位，做小角度锥形散布
                float tilt = (mRandom.GetUniformRandom() - 0.5f) * fountain.spread;
                float yaw = 2.0f * PI_F * mRandom.GetUniformRandom();
                glm::vec3 dir(std::sin(tilt) * std::cos(yaw),
                              std::sin(tilt) * std::sin(yaw),
                              std::cos(tilt));
                float speed = fountain.speed * (0.9f + 0.2f * mRandom.GetUniformRandom());
                p.velocity = dir * speed;

                p.accleration = glm::vec3(0.0f);
                p.density = Lagrangian3dPara::density;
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
         * 遍历粒子所在块及其 3x3x3 邻域块
         */
        void Solver::computeDensity()
        {
            const float h2 = mPs.supportRadius * mPs.supportRadius;
            // 每个粒子代表的质量 m = ρ0 * 粒子体积，保证静止时 ρ ≈ ρ0
            const float mass = Lagrangian3dPara::density * mPs.particleVolume;
            const int32_t particleNum = (int32_t)mPs.particles.size();

            for (int32_t i = 0; i < particleNum; i++)
            {
                particle3d &pi = mPs.particles[i];
                float density = 0.0f;

                for (int32_t k = 0; k < 27; k++)
                {
                    glm::uvec2 range = getNeighborRange(pi.blockId, k);
                    for (int32_t j = (int32_t)range.x; j < (int32_t)range.y; j++)
                    {
                        glm::vec3 delta = mPs.particles[j].position - pi.position;
                        float r2 = delta.x * delta.x + delta.y * delta.y + delta.z * delta.z;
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
         * 压强使用线性状态方程：p = k * (ρ - ρ0)（与 2D 版本保持一致）
         * 注意：相机以 +z 为屏幕上方，因此重力沿 -z，取
         *       (gravityX, gravityY, -gravityZ)，与 gravityZ 表示"向下重力大小"的约定一致
         */
        void Solver::computeAcceleration()
        {
            const float h = mPs.supportRadius;
            const float h2 = h * h;
            const float mass = Lagrangian3dPara::density * mPs.particleVolume;
            const float restDensity = Lagrangian3dPara::density;
            const float stiffness = Lagrangian3dPara::stiffness;
            const float viscosity = Lagrangian3dPara::viscosity;
            const int32_t particleNum = (int32_t)mPs.particles.size();

            const glm::vec3 gravity(Lagrangian3dPara::gravityX,
                                    Lagrangian3dPara::gravityY,
                                    -Lagrangian3dPara::gravityZ);

            // 第一步：由密度计算压强，并预计算 p / ρ^2
            for (int32_t i = 0; i < particleNum; i++)
            {
                particle3d &pi = mPs.particles[i];
                float delta = pi.density - restDensity;
                pi.pressure = (delta > 0.0f) ? stiffness * delta : 0.0f;
                pi.pressDivDens2 = pi.pressure / (pi.density * pi.density);
            }

            // 第二步：由压强梯度、粘性力与重力计算每个粒子的加速度
            for (int32_t i = 0; i < particleNum; i++)
            {
                particle3d &pi = mPs.particles[i];
                glm::vec3 acceleration = gravity;

                for (int32_t k = 0; k < 27; k++)
                {
                    glm::uvec2 range = getNeighborRange(pi.blockId, k);
                    for (int32_t j = (int32_t)range.x; j < (int32_t)range.y; j++)
                    {
                        if (j == i)
                            continue;

                        const particle3d &pj = mPs.particles[j];
                        glm::vec3 delta = pi.position - pj.position;
                        float r2 = delta.x * delta.x + delta.y * delta.y + delta.z * delta.z;
                        if (r2 >= h2 || r2 < 1e-12f)
                            continue;

                        float r = std::sqrt(r2);
                        glm::vec3 dir = delta / r;               // 由 j 指向 i 的单位向量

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
         */
        void Solver::integrate()
        {
            const float dt = Lagrangian3dPara::dt;
            const float maxSpeed = Lagrangian3dPara::maxVelocity;
            const int32_t particleNum = (int32_t)mPs.particles.size();

            for (int32_t i = 0; i < particleNum; i++)
            {
                particle3d &pi = mPs.particles[i];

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
         * 边界碰撞检测：粒子撞到容器六个面时，沿法向的位置被夹回容器内，
         * 法向速度反向并按 velocityAttenuation 衰减，切向速度保留（滑移边界）
         */
        void Solver::handleBoundary()
        {
            const float eps = Lagrangian3dPara::eps;
            const float attenuation = Lagrangian3dPara::velocityAttenuation;
            const glm::vec3 lower = mPs.lowerBound;
            const glm::vec3 upper = mPs.upperBound;
            const int32_t particleNum = (int32_t)mPs.particles.size();

            for (int32_t i = 0; i < particleNum; i++)
            {
                particle3d &pi = mPs.particles[i];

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

                if (pi.position.z < lower.z)
                {
                    pi.position.z = lower.z + eps;
                    if (pi.velocity.z < 0.0f)
                        pi.velocity.z = -pi.velocity.z * attenuation;
                }
                else if (pi.position.z > upper.z)
                {
                    pi.position.z = upper.z - eps;
                    if (pi.velocity.z > 0.0f)
                        pi.velocity.z = -pi.velocity.z * attenuation;
                }
            }
        }

        /**
         * 粒子消亡
         * 1) 任何离开容器范围的粒子直接被删除（防御性处理，正常情况下不会发生）；
         * 2) 粒子总数超过上限 maxParticleNum 时，回收水池最底部（z 最大）的多余粒子：
         *    注意三维场景里 -z 朝上、+z 朝下，所以"池底"是 z 最大的一侧，
         *    这一点和 2D（+y 朝上）正好相反。
         */
        void Solver::removeDeadParticles()
        {
            const Lagrangian3dPara::FountainSource3d &fountain = Lagrangian3dPara::fountain;
            const glm::vec3 lower = mPs.lowerBound;
            const glm::vec3 upper = mPs.upperBound;

            // 1) 找出需要删除的粒子（标号放在 mDeadFlags 里，避免在遍历时改动数组）
            mDeadFlags.assign(mPs.particles.size(), 0);

            for (size_t i = 0; i < mPs.particles.size(); i++)
            {
                const particle3d &pi = mPs.particles[i];
                if ((pi.position.x < lower.x) || (pi.position.x > upper.x) ||
                    (pi.position.y < lower.y) || (pi.position.y > upper.y) ||
                    (pi.position.z < lower.z) || (pi.position.z > upper.z))
                    mDeadFlags[i] = 1;                                 // 跑出容器：删除
            }

            // 2) 统计仍然存活的粒子数，若超过上限则回收最底部（z 最小）的多余粒子
            int32_t aliveNum = 0;
            for (size_t i = 0; i < mPs.particles.size(); i++)
                if (!mDeadFlags[i])
                    aliveNum++;

            int32_t excess = aliveNum - fountain.maxParticleNum;
            if (excess > 0)
            {
                // 按高度排序：z 越小越靠下，把它们回收掉，水柱和池面不受影响
                std::vector<int32_t> order;
                order.reserve(aliveNum);
                for (size_t i = 0; i < mPs.particles.size(); i++)
                    if (!mDeadFlags[i])
                        order.push_back((int32_t)i);

                std::sort(order.begin(), order.end(),
                          [this](int32_t a, int32_t b)
                          {
                              return mPs.particles[a].position.z < mPs.particles[b].position.z;
                          });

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
