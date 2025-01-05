#include "SceneView.h"

namespace FluidSimulation {

	SceneView::SceneView() {
		// 默认构造函数
	}

	SceneView::SceneView(GLFWwindow* window) {
		// 保存窗口指针并初始化
		this->window = window;
		glfwMakeContextCurrent(window);
		texture = -1;   // 初始化为无纹理
	}

	void SceneView::display() {
		// 创建场景视图窗口
		ImGui::Begin("Scene", NULL, ImGuiWindowFlags_NoCollapse);

		// 获取窗口大小
		ImVec2 windowSize = ImGui::GetWindowSize();

		// 如果有活动的模拟方法
		if (Manager::getInstance().getMethod() != NULL) {
			// 如果正在模拟或需要重新渲染
			if (simulating || texture == -1) {
				Manager::getInstance().getMethod()->simulate();  // 执行模拟
				texture = Manager::getInstance().getMethod()->getRenderedTexture();  // 获取渲染结果
				Glb::Timer::getInstance().timeFPS();  // 更新FPS
			}
			else if (!simulating) {
				// 静态显示时只更新纹理
				texture = Manager::getInstance().getMethod()->getRenderedTexture();
				Glb::Timer::getInstance().timeFPS();
			}
			// 显示FPS
			ImGui::Text(("FPS: " + Glb::Timer::getInstance().getFPS()).c_str());
		}

		// 居中显示渲染结果
		ImGui::SetCursorPosX((windowSize.x - imageWidth) * 0.5f);
		ImGui::SetCursorPosY(55);
		ImVec2 imageSize(imageWidth, imageHeight);
		
		// 显示图像
		if (Manager::getInstance().getMethod() == NULL) {
			ImGui::Image(NULL, imageSize);  // 无模拟方法时显示空图像
		}
		else { 
			ImGui::Image((ImTextureID)texture, imageSize); 
		}
		// 翻转UV坐标以正确显示OpenGL纹理
		ImGui::GetWindowDrawList()->AddImage((ImTextureID)texture,
			ImVec2(ImGui::GetItemRectMin().x, ImGui::GetItemRectMin().y), 
			ImVec2(ImGui::GetItemRectMax().x, ImGui::GetItemRectMax().y),
			ImVec2(0, 1), ImVec2(1, 0));

		// 处理鼠标交互
		if (ImGui::IsItemHovered() && Manager::getInstance().getMethod() != NULL) {
			// 获取鼠标位置
			glfwGetCursorPos(window, &mouseX, &mouseY);

			// 处理鼠标滚轮(缩放)
			Glb::Camera::getInstance().ProcessScale(static_cast<float>(ImGui::GetIO().MouseWheel));

			// 处理左键拖拽(旋转)
			if (ImGui::IsMouseDragging(0, 0.0f)) {
				if (!isLeftMouseDragging) {
					isLeftMouseDragging = true;
					lastMouseX = mouseX;
					lastMouseY = mouseY;
				}
				float deltaX = (float)(mouseX - lastMouseX);
				float deltaY = (float)(mouseY - lastMouseY);

				Glb::Camera::getInstance().ProcessRotate(glm::vec2(deltaX, deltaY));
				
				lastMouseX = mouseX;
				lastMouseY = mouseY;
			}
			else {
				isLeftMouseDragging = false;
			}

			// 处理右键拖拽(平移)
			if (ImGui::IsMouseDragging(1, 0.0f)) {
				if (!isRightMouseDragging) {
					isRightMouseDragging = true;
					lastMouseX = mouseX;
					lastMouseY = mouseY;
				}
				float deltaX = (float)(mouseX - lastMouseX);
				float deltaY = (float)(mouseY - lastMouseY);

				Glb::Camera::getInstance().ProcessMove(glm::vec2(deltaX, deltaY));

				lastMouseX = mouseX;
				lastMouseY = mouseY;
			}
			else {
				isRightMouseDragging = false;
			}
		}

		ImGui::End();
	}
}