#include "GridData2d.h"
#include "Configure.h"

namespace Glb
{
    // 构造函数,初始化默认值和网格尺寸
    GridData2d::GridData2d() : mDfltValue(0.0), mMax(0.0, 0.0), cellSize(Eulerian2dPara::theCellSize2d)
    {
        dim[0] = Eulerian2dPara::theDim2d[0];
        dim[1] = Eulerian2dPara::theDim2d[1];
    }

    // 拷贝构造函数
    GridData2d::GridData2d(const GridData2d &orig) : mDfltValue(orig.mDfltValue)
    {
        mData = orig.mData;
        mMax = orig.mMax;
        cellSize = orig.cellSize;
        dim[0] = orig.dim[0];
        dim[1] = orig.dim[1];
    }

    GridData2d::~GridData2d()
    {
    }

    // 赋值运算符重载
    GridData2d &GridData2d::operator=(const GridData2d &orig)
    {
        if (this != &orig)
        {
            mDfltValue = orig.mDfltValue;
            mData = orig.mData;
            mMax = orig.mMax;
            cellSize = orig.cellSize;
            dim[0] = orig.dim[0];
            dim[1] = orig.dim[1];
        }
        return *this;
    }

    // 用默认值初始化网格数据
    void GridData2d::initialize(double dfltValue)
    {
        mDfltValue = dfltValue;
        mData.resize(dim[0] * dim[1]);
        for (int i = 0; i < mData.size(); i++)
        {
            mData[i] = mDfltValue;
        }
        mMax[0] = dim[0] * cellSize;
        mMax[1] = dim[1] * cellSize;
    }

    // 访问指定位置的数据
    double &GridData2d::operator()(int i, int j)
    {
        return mData[i + j * dim[0]];
    }

    // 获取数据数组的引用
    ublas::vector<double> &GridData2d::data()
    {
        return mData;
    }

    // 将世界坐标转换为网格坐标
    void GridData2d::getCell(const glm::vec2 &pt, int &i, int &j)
    {
        i = (int)(pt[0] / cellSize);
        j = (int)(pt[1] / cellSize);
    }

    // 将世界坐标转换为网格内部坐标
    glm::vec2 GridData2d::worldToSelf(const glm::vec2 &pt) const
    {
        return pt;
    }

    // 对给定位置进行插值计算
    double GridData2d::interpolate(const glm::vec2 &pt)
    {
        glm::vec2 pos = worldToSelf(pt);
        if (pos[0] < 0 || pos[1] < 0 || pos[0] > mMax[0] || pos[1] > mMax[1])
            return mDfltValue;

        int i = (int)(pos[0] / cellSize);
        int j = (int)(pos[1] / cellSize);

        // 线性插值
        float x = (pos[0] / cellSize);
        float y = (pos[1] / cellSize);

        float s1 = x - i;
        float t1 = y - j;
        float s0 = 1.0 - s1;
        float t0 = 1.0 - t1;

        double tmp = s0 * t0 * (*this)(i, j) + s0 * t1 * (*this)(i, j + 1) + s1 * t0 * (*this)(i + 1, j) + s1 * t1 * (*this)(i + 1, j + 1);

        return tmp;
    }

    // X方向速度网格的构造函数
    GridData2dX::GridData2dX() : GridData2d()
    {
        dim[0]++;
    }

    GridData2dX::~GridData2dX()
    {
    }

    // 初始化X方向速度网格
    void GridData2dX::initialize(double dfltValue)
    {
        mDfltValue = dfltValue;
        mData.resize((dim[0]) * dim[1]);
        for (int i = 0; i < mData.size(); i++)
        {
            mData[i] = mDfltValue;
        }
        mMax[0] = dim[0] * cellSize;
        mMax[1] = dim[1] * cellSize;
    }

    // 访问X方向速度网格的指定位置
    double &GridData2dX::operator()(int i, int j)
    {
        return mData[i + j * (dim[0])];
    }

    // 将世界坐标转换为X方向速度网格坐标
    glm::vec2 GridData2dX::worldToSelf(const glm::vec2 &pt) const
    {
        return pt + glm::vec2(-cellSize / 2.0, 0.0);
    }

    // Y方向速度网格的构造函数
    GridData2dY::GridData2dY() : GridData2d()
    {
        dim[1]++;
    }

    GridData2dY::~GridData2dY()
    {
    }

    // 初始化Y方向速度网格
    void GridData2dY::initialize(double dfltValue)
    {
        mDfltValue = dfltValue;
        mData.resize(dim[0] * (dim[1]));
        for (int i = 0; i < mData.size(); i++)
        {
            mData[i] = mDfltValue;
        }
        mMax[0] = dim[0] * cellSize;
        mMax[1] = dim[1] * cellSize;
    }

    // 访问Y方向速度网格的指定位置
    double &GridData2dY::operator()(int i, int j)
    {
        return mData[i + j * dim[0]];
    }

    // 将世界坐标转换为Y方向速度网格坐标
    glm::vec2 GridData2dY::worldToSelf(const glm::vec2 &pt) const
    {
        return pt + glm::vec2(0.0, -cellSize / 2.0);
    }

    // 三次插值网格的构造函数
    CubicGridData2d::CubicGridData2d() : GridData2d()
    {
    }

    CubicGridData2d::CubicGridData2d(const CubicGridData2d &orig) : GridData2d(orig)
    {
    }

    CubicGridData2d::~CubicGridData2d()
    {
    }

    // 三次插值辅助函数
    double CubicGridData2d::cubic(double q1, double q2, double q3, double q4, double t)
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
    double CubicGridData2d::interpX(int i, int j, double fracty, double fractx)
    {
        double tmp1 = interpY(i - 1 < 0 ? i : i - 1, j, fracty);
        double tmp2 = interpY(i, j, fracty);
        double tmp3 = interpY(i + 1, j, fracty);
        double tmp4 = interpY(i + 2, j, fracty);

        double tmp = cubic(tmp1, tmp2, tmp3, tmp4, fractx);
        return tmp;
    }

    // Y方向的三次插值
    double CubicGridData2d::interpY(int i, int j, double fracty)
    {
        double tmp1 = (*this)(i, j - 1 < 0 ? j : j - 1);
        double tmp2 = (*this)(i, j);
        double tmp3 = (*this)(i, j + 1);
        double tmp4 = (*this)(i, j + 2);

        double tmp = cubic(tmp1, tmp2, tmp3, tmp4, fracty);
        return tmp;
    }

    // 对给定位置进行三次插值计算
    double CubicGridData2d::interpolate(const glm::vec2 &pt)
    {
        glm::vec2 pos = worldToSelf(pt);
        if (pos[0] < 0 || pos[1] < 0 || pos[0] > mMax[0] || pos[1] > mMax[1])
            return mDfltValue;

        int i = (int)(pos[0] / cellSize);
        int j = (int)(pos[1] / cellSize);

        double scale = 1.0 / cellSize;
        double fractx = scale * (pos[0] - i * cellSize);
        double fracty = scale * (pos[1] - j * cellSize);

        assert(fractx < 1.0 && fractx >= 0);
        assert(fracty < 1.0 && fracty >= 0);

        double tmp = interpX(i, j, fracty, fractx);
        return tmp;
    }
}
