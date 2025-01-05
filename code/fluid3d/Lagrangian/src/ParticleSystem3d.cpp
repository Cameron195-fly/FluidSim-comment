#include "ParticleSystem3d.h"
#include <iostream>
#include <algorithm>
#include <Global.h>

namespace FluidSimulation
{
    namespace Lagrangian3d
    {
        ParticleSystem3d::ParticleSystem3d()
        {
            // 构造函数,成员变量已在头文件中初始化
        }

        ParticleSystem3d::~ParticleSystem3d()
        {
            // 析构函数,vector会自动清理内存
        }

        void ParticleSystem3d::setContainerSize(glm::vec3 corner = glm::vec3(0.0, 0.0, 0.0), 
                                              glm::vec3 size = glm::vec3(1, 1, 1))
        {
            // 应用缩放
            size *= Lagrangian3dPara::scale;

            // 设置容器边界,考虑支持半径
            lowerBound = corner - supportRadius + particleDiameter;
            upperBound = corner + size + supportRadius - particleDiameter;
            containerCenter = (lowerBound + upperBound) / 2.0f;
            size = upperBound - lowerBound;

            // 计算空间划分的块数量
            blockNum.x = floor(size.x / supportRadius);
            blockNum.y = floor(size.y / supportRadius);
            blockNum.z = floor(size.z / supportRadius);

            // 计算每个块的大小
            blockSize = glm::vec3(size.x / blockNum.x, 
                                size.y / blockNum.y, 
                                size.z / blockNum.z);

            // 初始化块偏移数组(用于邻居搜索)
            blockIdOffs.resize(27);
            int p = 0;
            for (int k = -1; k <= 1; k++)
            {
                for (int j = -1; j <= 1; j++)
                {
                    for (int i = -1; i <= 1; i++)
                    {
                        blockIdOffs[p] = blockNum.x * blockNum.y * k + blockNum.x * j + i;
                        p++;
                    }
                }
            }

            // 清空粒子数组
            particles.clear();
        }

        int32_t ParticleSystem3d::addFluidBlock(glm::vec3 lowerCorner, glm::vec3 upperCorner, glm::vec3 v0, float particleSpace)
        {

            lowerCorner *= Lagrangian3dPara::scale;
            upperCorner *= Lagrangian3dPara::scale;

            glm::vec3 size = upperCorner - lowerCorner;

            if (lowerCorner.x < lowerBound.x ||
                lowerCorner.y < lowerBound.y ||
                lowerCorner.z < lowerBound.z ||
                upperCorner.x > upperBound.x ||
                upperCorner.y > upperBound.y ||
                upperCorner.z > upperBound.z)
            {
                return 0;
            }

            glm::uvec3 particleNum = glm::uvec3(size.x / particleSpace, size.y / particleSpace, size.z / particleSpace);
            std::vector<particle3d> tempParticles(particleNum.x * particleNum.y * particleNum.z);

            Glb::RandomGenerator rand;
            int p = 0;
            for (int idX = 0; idX < particleNum.x; idX++)
            {
                for (int idY = 0; idY < particleNum.y; idY++)
                {
                    for (int idZ = 0; idZ < particleNum.z; idZ++)
                    {
                        float x = (idX + rand.GetUniformRandom()) * particleSpace;
                        float y = (idY + rand.GetUniformRandom()) * particleSpace;
                        float z = (idZ + rand.GetUniformRandom()) * particleSpace;
                        tempParticles[p].position = lowerCorner + glm::vec3(x, y, z);
                        tempParticles[p].blockId = getBlockIdByPosition(tempParticles[p].position);
                        tempParticles[p].density = Lagrangian3dPara::density;
                        tempParticles[p].velocity = v0;
                        p++;
                    }
                }
            }

            particles.insert(particles.end(), tempParticles.begin(), tempParticles.end());
            return particles.size();
        }

        uint32_t ParticleSystem3d::getBlockIdByPosition(glm::vec3 position)
        {
            // 检查位置是否在容器范围内
            if (position.x < lowerBound.x ||
                position.y < lowerBound.y ||
                position.z < lowerBound.z ||
                position.x > upperBound.x ||
                position.y > upperBound.y ||
                position.z > upperBound.z)
            {
                return -1;
            }

            // 计算位置所在的块ID
            glm::vec3 deltePos = position - lowerBound;
            uint32_t c = floor(deltePos.x / blockSize.x);
            uint32_t r = floor(deltePos.y / blockSize.y);
            uint32_t h = floor(deltePos.z / blockSize.z);
            return h * blockNum.x * blockNum.y + r * blockNum.x + c;
        }

        void ParticleSystem3d::updateBlockInfo()
        {
            // 根据块ID对粒子进行排序
            std::sort(particles.begin(), particles.end(),
                      [=](particle3d &first, particle3d &second)
                      {
                          return first.blockId < second.blockId;
                      });

            // 更新每个块中粒子的范围
            blockExtens = std::vector<glm::uvec2>(blockNum.x * blockNum.y * blockNum.z, glm::uvec2(0, 0));
            int curBlockId = 0;
            int left = 0;
            int right;
            for (right = 0; right < particles.size(); right++)
            {
                if (particles[right].blockId != curBlockId)
                {
                    blockExtens[curBlockId] = glm::uvec2(left, right);
                    left = right;
                    curBlockId = particles[right].blockId;
                }
            }
            blockExtens[curBlockId] = glm::uvec2(left, right);
        }

    }
}
