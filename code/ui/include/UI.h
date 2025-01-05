#pragma once
#ifndef __UI_H__
#define __UI_H__

#include "glad/glad.h"
#include "glfw3.h"

#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"

#include "Manager.h"
#include "Logger.h"

namespace FluidSimulation 
{
	using namespace std;

	// UI主类
	// 负责初始化OpenGL环境并运行整个图形界面系统
	class UI {
	public:
		UI();
		void run();  // 初始化并运行UI主循环
	};
}

#endif