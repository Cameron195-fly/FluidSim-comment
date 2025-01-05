#include "GridData3d.h"
#include "Configure.h"

namespace Glb
{
    // 构造函数,初始化默认值和网格尺寸
    GridData3d::GridData3d() : mDfltValue(0.0), mMax(0.0, 0.0, 0.0), cellSize(Eulerian3dPara::theCellSize3d)
    {
        dim[0] = Eulerian3dPara::theDim3d[0];
        dim[1] = Eulerian3dPara::theDim3d[1];
        dim[2] = Eulerian3dPara::theDim3d[2];
    }

    // 拷贝构造函数
    GridData3d::GridData3d(const GridData3d &orig) : mDfltValue(orig.mDfltValue)
    {
        mData = orig.mData;
        mMax = orig.mMax;
        cellSize = orig.cellSize;
        dim[0] = orig.dim[0];
        dim[1] = orig.dim[1];
        dim[2] = orig.dim[2];
    }

    GridData3d::~GridData3d()
    {
    }

    // 赋值运算符重载
    GridData3d &GridData3d::operator=(const GridData3d &orig)
    {
        if (this != &orig)
        {
            mDfltValue = orig.mDfltValue;
            mData = orig.mData;
            mMax = orig.mMax;
            cellSize = orig.cellSize;
            dim[0] = orig.dim[0];
            dim[1] = orig.dim[1];
            dim[2] = orig.dim[2];
        }
        return *this;
    }

    // 用默认值初始化网格数据
    void GridData3d::initialize(double dfltValue)
    {
        mDfltValue = dfltValue;
        mData.resize(dim[0] * dim[1] * dim[2]);
        for (int i = 0; i < mData.size(); i++)
        {
            mData[i] = mDfltValue;
        }
        mMax[0] = dim[0] * cellSize;
        mMax[1] = dim[1] * cellSize;
        mMax[2] = dim[2] * cellSize;
    }

    // 访问指定位置的数据
    double &GridData3d::operator()(int i, int j, int k)
    {
        return mData[i + j * dim[0] + k * dim[0] * dim[1]];
    }

    // 获取数据数组的引用
    ublas::vector<double> &GridData3d::data()
    {
        return mData;
    }

    // 将世界坐标转换为网格坐标
    void GridData3d::getCell(const glm::vec3 &pt, int &i, int &j, int &k)
    {
        i = (int)(pt[0] / cellSize);
        j = (int)(pt[1] / cellSize);
        k = (int)(pt[2] / cellSize);
    }

    // 将世界坐标转换为网格内部坐标
    glm::vec3 GridData3d::worldToSelf(const glm::vec3 &pt) const
    {
        return pt;
    }

    // 对给定位置进行插值计算
    double GridData3d::interpolate(const glm::vec3 &pt)
    {
        glm::vec3 pos = worldToSelf(pt);
        if (pos[0] < 0 || pos[1] < 0 || pos[2] < 0 || pos[0] > mMax[0] || pos[1] > mMax[1] || pos[2] > mMax[2])
            return mDfltValue;

        int i = (int)(pos[0] / cellSize);
        int j = (int)(pos[1] / cellSize);
        int k = (int)(pos[2] / cellSize);

        // 三线性插值
        float x = (pos[0] / cellSize);
        float y = (pos[1] / cellSize);
        float z = (pos[2] / cellSize);

        float s1 = x - i;
        float t1 = y - j;
        float u1 = z - k;
        float s0 = 1.0 - s1;
        float t0 = 1.0 - t1;
        float u0 = 1.0 - u1;

        double tmp = u0 * (s0 * t0 * (*this)(i, j, k) + s0 * t1 * (*this)(i, j + 1, k) + s1 * t0 * (*this)(i + 1, j, k) + s1 * t1 * (*this)(i + 1, j + 1, k)) +
                    u1 * (s0 * t0 * (*this)(i, j, k + 1) + s0 * t1 * (*this)(i, j + 1, k + 1) + s1 * t0 * (*this)(i + 1, j, k + 1) + s1 * t1 * (*this)(i + 1, j + 1, k + 1));

        return tmp;
    }

    // X方向速度网格的构造函数
    GridData3dX::GridData3dX() : GridData3d()
    {
        dim[0]++;
    }

    GridData3dX::~GridData3dX()
    {
    }

    // 初始化X方向速度网格
    void GridData3dX::initialize(double dfltValue)
    {
        mDfltValue = dfltValue;
        mData.resize((dim[0]) * dim[1] * dim[2]);
        for (int i = 0; i < mData.size(); i++)
        {
            mData[i] = mDfltValue;
        }
        mMax[0] = dim[0] * cellSize;
        mMax[1] = dim[1] * cellSize;
        mMax[2] = dim[2] * cellSize;
    }

    // 访问X方向速度网格的指定位置
    double &GridData3dX::operator()(int i, int j, int k)
    {
        return mData[i + j * (dim[0]) + k * (dim[0]) * dim[1]];
    }

    // 将世界坐标转换为X方向速度网格坐标
    glm::vec3 GridData3dX::worldToSelf(const glm::vec3 &pt) const
    {
        return pt + glm::vec3(-cellSize / 2.0, 0.0, 0.0);
    }

    // Y方向速度网格的构造函数
    GridData3dY::GridData3dY() : GridData3d()
    {
        dim[1]++;
    }

    GridData3dY::~GridData3dY()
    {
    }

    // 初始化Y方向速度网格
    void GridData3dY::initialize(double dfltValue)
    {
        mDfltValue = dfltValue;
        mData.resize(dim[0] * (dim[1]) * dim[2]);
        for (int i = 0; i < mData.size(); i++)
        {
            mData[i] = mDfltValue;
        }
        mMax[0] = dim[0] * cellSize;
        mMax[1] = dim[1] * cellSize;
        mMax[2] = dim[2] * cellSize;
    }

    // 访问Y方向速度网格的指定位置
    double &GridData3dY::operator()(int i, int j, int k)
    {
        return mData[i + j * dim[0] + k * dim[0] * (dim[1])];
    }

    // 将世界坐标转换为Y方向速度网格坐标
    glm::vec3 GridData3dY::worldToSelf(const glm::vec3 &pt) const
    {
        return pt + glm::vec3(0.0, -cellSize / 2.0, 0.0);
    }

    // Z方向速度网格的构造函数
    GridData3dZ::GridData3dZ() : GridData3d()
    {
        dim[2]++;
    }

    GridData3dZ::~GridData3dZ()
    {
    }

    // 初始化Z方向速度网格
    void GridData3dZ::initialize(double dfltValue)
    {
        mDfltValue = dfltValue;
        mData.resize(dim[0] * dim[1] * (dim[2]));
        for (int i = 0; i < mData.size(); i++)
        {
            mData[i] = mDfltValue;
        }
        mMax[0] = dim[0] * cellSize;
        mMax[1] = dim[1] * cellSize;
        mMax[2] = dim[2] * cellSize;
    }

    // 访问Z方向速度网格的指定位置
    double &GridData3dZ::operator()(int i, int j, int k)
    {
        return mData[i + j * dim[0] + k * dim[0] * dim[1]];
    }

    // 将世界坐标转换为Z方向速度网格坐标
    glm::vec3 GridData3dZ::worldToSelf(const glm::vec3 &pt) const
    {
        return pt + glm::vec3(0.0, 0.0, -cellSize / 2.0);
    }

    // 三次插值网格的构造函数
    CubicGridData3d::CubicGridData3d() : GridData3d()
    {
    }

    CubicGridData3d::CubicGridData3d(const CubicGridData3d &orig) : GridData3d(orig)
    {
    }

    CubicGridData3d::~CubicGridData3d()
    {
    }

    // 三次插值辅助函数
    double CubicGridData3d::cubic(double q1, double q2, double q3, double q4, double t)
    {
        double t2 = t * t;
        double t3 = t2 * t;

        double c1 = 2 * t3 - 3 * t2 + 1;
        double c2 = -2 * t3 + 3 * t2;
        double c3 = t3 - 2 * t2 + t;
        double c4 = t3 - t2;

        return (c1 * q2 + c2 * q3 + c3 * (q3 - q1) + c4 * (q4 - q2));
    }

    // X方向的三次插值
    double CubicGridData3d::interpX(int i, int j, int k, double fracty, double fractx)
    {
        double tmp1 = interpY(i - 1 < 0 ? i : i - 1, j, k, fracty);
        double tmp2 = interpY(i, j, k, fracty);
        double tmp3 = interpY(i + 1, j, k, fracty);
        double tmp4 = interpY(i + 2, j, k, fracty);

        double tmp = cubic(tmp1, tmp2, tmp3, tmp4, fractx);
        return tmp;
    }

    // Y方向的三次插值
    double CubicGridData3d::interpY(int i, int j, int k, double fracty)
    {
        double tmp1 = (*this)(i, j - 1 < 0 ? j : j - 1, k);
        double tmp2 = (*this)(i, j, k);
        double tmp3 = (*this)(i, j + 1, k);
        double tmp4 = (*this)(i, j + 2, k);

        double tmp = cubic(tmp1, tmp2, tmp3, tmp4, fracty);
        return tmp;
    }

    // 对给定位置进行三次插值计算
    double CubicGridData3d::interpolate(const glm::vec3 &pt)
    {
        glm::vec3 pos = worldToSelf(pt);
        if (pos[0] < 0 || pos[1] < 0 || pos[2] < 0 || pos[0] > mMax[0] || pos[1] > mMax[1] || pos[2] > mMax[2])
            return mDfltValue;

        int i = (int)(pos[0] / cellSize);
        int j = (int)(pos[1] / cellSize);
        int k = (int)(pos[2] / cellSize);

        double scale = 1.0 / cellSize;
        double fractx = scale * (pos[0] - i * cellSize);
        double fracty = scale * (pos[1] - j * cellSize);
        double fractz = scale * (pos[2] - k * cellSize);

        assert(fractx < 1.0 && fractx >= 0);
        assert(fracty < 1.0 && fracty >= 0);
        assert(fractz < 1.0 && fractz >= 0);

        double tmp1 = interpX(i, j, k - 1 < 0 ? k : k - 1, fracty, fractx);
        double tmp2 = interpX(i, j, k, fracty, fractx);
        double tmp3 = interpX(i, j, k + 1, fracty, fractx);
        double tmp4 = interpX(i, j, k + 2, fracty, fractx);

        double tmp = cubic(tmp1, tmp2, tmp3, tmp4, fractz);
        return tmp;
    }
}
