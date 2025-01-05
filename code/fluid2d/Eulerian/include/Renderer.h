#pragma once
#ifndef __EULERIAN_2D_RENDERER_H__
#define __EULERIAN_2D_RENDERER_H__

#include <glad/glad.h>
#include <glfw3.h>

#include <chrono>
#include <vector>
#include "Shader.h"
#include <glm/glm.hpp>

#include "MACGrid2d.h"
#include "Configure.h"
#include <Logger.h>

namespace FluidSimulation
{
	namespace Eulerian2d
	{
		// 欧拉法流体渲染器类
		// 负责将MAC网格中的流体数据可视化
		class Renderer
		{
		public:
			Renderer();

			void draw(MACGrid2d &mGrid);          // 绘制MAC网格
			GLuint getTextureID();                // 获取渲染结果的纹理ID

		private:
			void loadTexture();                   // 加载烟雾纹理

			Glb::Shader *shader = nullptr;        // 着色器程序

			GLuint VAO = 0;                       // 顶点数组对象
			GLuint VBO = 0;                       // 顶点缓冲对象
			GLuint EBO = 0;                       // 索引缓冲对象

			GLuint FBO = 0;                       // 帧缓冲对象
			GLuint textureGridID = 0;             // 网格纹理ID
			GLuint texturePixelID = 0;            // 像素纹理ID
			GLuint RBO = 0;                       // 渲染缓冲对象
			GLuint smokeTexture = 0;              // 烟雾纹理ID
		};
	}
}

#endif
