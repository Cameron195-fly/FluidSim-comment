#pragma once
#ifndef __SCENE_VIEW_H__
#define __SCENE_VIEW_H__

#include <iostream>
#include <thread>

// OpenGL相关头文件
#include "glad/glad.h"
#include "glfw3.h"

// ImGui相关头文件
#include "imgui.h"
#include "imgui_internal.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"

// 项目相关头文件
#include "Configure.h"
#include "Component.h"
#include "Global.h"
#include "Manager.h"

namespace FluidSimulation {
	// 场景视图类
	// 负责显示流体模拟结果和处理相机交互
	class SceneView {
	public:
		GLFWwindow* window;		// GLFW窗口
		ImVec2 pos;				// 视图位置

		GLuint texture;			// 渲染结果纹理

		// 鼠标交互状态
		bool isMouseHovering = false;			// 鼠标是否悬停在视图上
		bool isLeftMouseDragging = false;		// 左键拖拽状态(用于旋转)
		bool isRightMouseDragging = false;		// 右键拖拽状态(用于平移)
		double lastMouseX = 0.0;				// 上一帧鼠标X坐标
		double lastMouseY = 0.0;				// 上一帧鼠标Y坐标
		double mouseX, mouseY;					// 当前鼠标坐标

	public:
		SceneView();
		SceneView(GLFWwindow* window);
		void display();			// 显示场景并处理交互
	};
}

#endif