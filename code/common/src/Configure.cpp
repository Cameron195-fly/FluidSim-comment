#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#include <io.h>
#endif

#include "Configure.h"

// 系统配置参数
int imageWidth = 600;       // 渲染分辨率宽度
int imageHeight = 600;      // 渲染分辨率高度

int windowWidth = 1080;     // 窗口默认宽度
int windowHeight = 960;     // 窗口默认高度

float fontSize = 16.0f;     // 字体大小

bool simulating = false;    // 模拟状态，用于切换暂停

// 2D欧拉方法相关参数
namespace Eulerian2dPara
{
    // MAC网格参数
    int theDim2d[2] = {100, 100};   // 网格维度
    float theCellSize2d = 0.5;      // 网格单元大小
    
    // 烟雾源的配置参数
    std::vector<SourceSmoke> source = {
        {   // 源的位置                      // 初始速度           // 密度  // 温度
            glm::ivec2(theDim2d[0] / 3, 0), glm::vec2(0.0f, 1.0f), 1.0f, 1.0f
        }
    };

    bool addSolid = true;           // 是否添加固体边界

    // 渲染器设置
    float contrast = 1;             // 对比度
    int drawModel = 0;             // 绘制模式
    int gridNum = theDim2d[0];     // 网格数量

    // 求解器设置
    float dt = 0.01;               // 时间步长
    float airDensity = 1.3;        // 空气密度
    float ambientTemp = 0.0;       // 环境温度
    float boussinesqAlpha = 500.0; // Boussinesq力公式中的alpha参数
    float boussinesqBeta = 2500.0; // Boussinesq力公式中的beta参数
}

// 3D欧拉方法相关参数
namespace Eulerian3dPara
{
    // MAC网格参数
    int theDim3d[3] = {12, 36, 36}; // 网格维度(确保 x <= y = z)
    float theCellSize3d = 0.5;      // 网格单元大小
    std::vector<SourceSmoke> source = {
        {glm::ivec3(theDim3d[0] / 2, theDim3d[1] / 2, 0), glm::vec3(0.0f, 0.0f, 1.0f), 1.0f, 1.0f}
    };
    bool addSolid = true;           // 是否添加固体边界

    // 渲染器设置
    float contrast = 1;             // 对比度
    bool oneSheet = true;           // 是否只显示一个切片
    float distanceX = 0.51;         // X轴切片位置
    float distanceY = 0.51;         // Y轴切片位置
    float distanceZ = 0.985;        // Z轴切片位置
    bool xySheetsON = true;         // 是否显示XY平面切片
    bool yzSheetsON = true;         // 是否显示YZ平面切片
    bool xzSheetsON = true;         // 是否显示XZ平面切片
    int drawModel = 0;              // 绘制模式
    int gridNumX = (int)((float)theDim3d[0] / theDim3d[2] * 100);  // X轴网格数
    int gridNumY = (int)((float)theDim3d[1] / theDim3d[2] * 100);  // Y轴网格数
    int gridNumZ = 100;             // Z轴网格数
    int xySheetsNum = 3;            // XY平面切片数量
    int yzSheetsNum = 3;            // YZ平面切片数量
    int xzSheetsNum = 3;            // XZ平面切片数量

    // 求解器设置
    float dt = 0.01;                // 时间步长
    float airDensity = 1.3;         // 空气密度
    float ambientTemp = 0.0;        // 环境温度
    float boussinesqAlpha = 500.0;  // Boussinesq力公式中的alpha参数
    float boussinesqBeta = 2500.0;  // Boussinesq力公式中的beta参数
}

// 2D拉格朗日方法相关参数
namespace Lagrangian2dPara
{
    // 缩放系数
    float scale = 1.4f;

    // 流体块初始配置：喷泉水池（容器底部的一薄层水）
    std::vector<FluidBlock> fluidBlocks = {
        {   // 左下角坐标             // 右上角坐标           // 初始速度              // 粒子间距
            glm::vec2(-0.96f, -0.99f), glm::vec2(0.96f, -0.95f), glm::vec2(0.0f, 0.0f), 0.02f
        }
    };

    // 喷泉发射器配置：在容器底部中央向上持续喷出流体
    FountainSource fountain;

    // 默认使用 metaball 屏幕空间流体渲染（B 类 bonus，可在 Inspector 切回原始粒子）
    int renderMode = 1;

    // 求解器设置
    float dt = 0.0012;              // 时间步长（SPH 稳定性要求：dt 越小越稳定）
    int substep = 4;                // 每个渲染帧内的子步数
    float maxVelocity = 10;         // 最大允许速度
    float velocityAttenuation = 0.7; // 碰撞后的速度衰减系数
    float eps = 1e-5;               // 一个很小的距离，用于边界处理，防止粒子穿过边界

    // 粒子系统参数
    float supportRadius = 0.04;      // 在此半径内的相邻粒子会对当前粒子产生影响
    float particleRadius = 0.01;     // 粒子的半径
    float particleDiameter = particleRadius * 2.0;  // 粒子直径
    float gravityX = 0.0f;          // x轴上的加速度
    float gravityY = 9.8f;          // y轴上的加速度（向下的重力大小）
    float density = 1000.0f;        // 流体静止密度
    float stiffness = 100.0f;       // 刚度（越大越不可压）
    float exponent = 7.0f;          // Tait 方程的压力指数（本实现使用线性状态方程，
                                    // 该参数保留给"非线性状态方程"对比实验使用）
    float viscosity = 0.03f;        // 粘度
}

// 3D拉格朗日方法相关参数
namespace Lagrangian3dPara
{
    // 缩放系数
    float scale = 1.2f;
    
    // 流体块初始配置：喷泉水池（容器中间的一块薄水层，z 方向占 2 层粒子）
    std::vector<FluidBlock> fluidBlocks = {
        {
            glm::vec3(0.2f, 0.2f, 0.0f), glm::vec3(0.8f, 0.8f, 0.05f), glm::vec3(0.0f, 0.0f, 0.0f), 0.02f
        }
    };

    // 3D 喷泉发射器配置：在水池中央向上（+z 方向）持续喷出流体
    FountainSource3d fountain;

    // 默认使用带光照的球体 impostor 渲染（B 类 bonus，可在 Inspector 切回原始点精灵）
    int renderMode = 1;

    // 求解器设置
    float dt = 0.002;               // 时间步长
    int substep = 2;                // 子步数
    float maxVelocity = 10;         // 最大允许速度
    float velocityAttenuation = 0.7; // 碰撞后的速度衰减系数
    float eps = 1e-5;               // 一个很小的距离，用于边界处理

    // 粒子系统参数
    float supportRadius = 0.04;      // 支持半径
    float particleRadius = 0.01;     // 粒子半径
    float particleDiameter = particleRadius * 2.0;  // 粒子直径

    float gravityX = 0.0f;          // x轴重力
    float gravityY = 0.0f;          // y轴重力
    float gravityZ = 9.8f;          // z轴重力大小（向下，求解器里取 -gravityZ，+z 朝上）

    float density = 1000.0f;        // 密度
    float stiffness = 50.0f;        // 刚度（越大越不可压）
    float exponent = 7.0f;          // 压力指数（保留给非线性状态方程对比实验）
    float viscosity = 1e-4f;        // 粘度
}

// 存储系统的所有组件
std::vector<Glb::Component *> methodComponents;

// 资源路径
std::string shaderPath = "../../../../code/resources/shaders";
std::string picturePath = "../../../../code/resources/pictures";

#ifdef _WIN32
static bool resourceFileExists(const std::string &path)
{
    return _access(path.c_str(), 0) == 0;
}

static bool resolveResourcePaths()
{
    char exePath[MAX_PATH] = { 0 };
    DWORD length = GetModuleFileNameA(NULL, exePath, MAX_PATH);
    if (length == 0 || length >= MAX_PATH)
        return false;

    std::string dir(exePath, length);
    size_t slash = dir.find_last_of("\\/");
    if (slash == std::string::npos)
        return false;
    dir = dir.substr(0, slash);

    for (int level = 0; level < 10; level++)
    {
        const std::string shaders = dir + "/code/resources/shaders";
        if (resourceFileExists(shaders + "/DrawParticles2d.vert"))
        {
            shaderPath = shaders;
            picturePath = dir + "/code/resources/pictures";
            return true;
        }

        const std::string localShaders = dir + "/resources/shaders";
        if (resourceFileExists(localShaders + "/DrawParticles2d.vert"))
        {
            shaderPath = localShaders;
            picturePath = dir + "/resources/pictures";
            return true;
        }

        size_t pos = dir.find_last_of("\\/");
        if (pos == std::string::npos)
            break;
        dir = dir.substr(0, pos);
    }
    return false;
}

static const bool g_resourcePathsResolved = resolveResourcePaths();
#endif