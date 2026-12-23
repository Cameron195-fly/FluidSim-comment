/**
 * InspectorView.cpp: 检视器视图实现文件
 * 显示和编辑流体模拟参数
 */

#include "InspectorView.h"

namespace FluidSimulation
{
    static void reloadSceneAfterPreset(GLFWwindow *window, const char *logMessage)
    {
        if (Manager::getInstance().getMethod() == NULL)
            return;
        glfwMakeContextCurrent(window);
        Manager::getInstance().getMethod()->init();
        simulating = false;
        Manager::getInstance().getSceneView()->texture = -1;
        Glb::Logger::getInstance().addLog(logMessage);
    }

    // ---------- 2D 场景预设：仅修改初始场景数据，不修改 SPH 算法 ----------
    static void set2dFountainPreset()
    {
        Lagrangian2dPara::scale = 1.4f;
        Lagrangian2dPara::fluidBlocks = {
            { glm::vec2(-0.96f, -0.99f), glm::vec2(0.96f, -0.95f), glm::vec2(0.0f), 0.02f }
        };
        Lagrangian2dPara::fountain.enable = true;
        Lagrangian2dPara::fountain.position = glm::vec2(0.0f, -0.93f);
        Lagrangian2dPara::fountain.width = 0.05f;
        Lagrangian2dPara::fountain.speed = 6.0f;
        Lagrangian2dPara::fountain.spread = 0.15f;
        Lagrangian2dPara::fountain.rate = 750.0f;
        Lagrangian2dPara::fountain.maxParticleNum = 1800;
    }

    static void set2dStaticPreset()
    {
        Lagrangian2dPara::scale = 1.4f;
        Lagrangian2dPara::fluidBlocks = {
            { glm::vec2(-0.30f, -0.99f), glm::vec2(0.30f, 0.15f), glm::vec2(0.0f), 0.02f }
        };
        Lagrangian2dPara::fountain.enable = false;
        Lagrangian2dPara::fountain.maxParticleNum = 6000;
    }

    static void set2dDamPreset()
    {
        Lagrangian2dPara::scale = 1.4f;
        Lagrangian2dPara::fluidBlocks = {
            { glm::vec2(-0.96f, -0.99f), glm::vec2(-0.25f, 0.15f), glm::vec2(0.0f), 0.02f }
        };
        Lagrangian2dPara::fountain.enable = false;
        Lagrangian2dPara::fountain.maxParticleNum = 6000;
    }

    // ---------- 3D 场景预设：仅修改初始场景数据，不修改 SPH 算法 ----------
    static void set3dFountainPreset()
    {
        Lagrangian3dPara::scale = 1.2f;
        Lagrangian3dPara::fluidBlocks = {
            { glm::vec3(0.2f, 0.2f, 0.0f), glm::vec3(0.8f, 0.8f, 0.05f), glm::vec3(0.0f), 0.02f }
        };
        Lagrangian3dPara::fountain.enable = true;
        Lagrangian3dPara::fountain.position = glm::vec3(0.5f, 0.5f, 0.08f);
        Lagrangian3dPara::fountain.radius = 0.040f;
        Lagrangian3dPara::fountain.speed = 4.0f;
        Lagrangian3dPara::fountain.spread = 0.08f;
        Lagrangian3dPara::fountain.rate = 1600.0f;
        Lagrangian3dPara::fountain.maxParticleNum = 6000;
    }

    static void set3dStaticPreset()
    {
        Lagrangian3dPara::scale = 1.2f;
        // 中心小水块：下落/对称坍塌，与左侧高水墙的 dam break 明显区分。
        Lagrangian3dPara::fluidBlocks = {
            { glm::vec3(0.35f, 0.35f, 0.0f), glm::vec3(0.65f, 0.65f, 0.25f), glm::vec3(0.0f), 0.025f }
        };
        Lagrangian3dPara::fountain.enable = false;
        Lagrangian3dPara::fountain.maxParticleNum = 6000;
    }

    static void set3dDamPreset()
    {
        Lagrangian3dPara::scale = 1.2f;
        // 左侧高水墙：向右倒塌，形成明显区别于 Static 小水块的 dam break。
        Lagrangian3dPara::fluidBlocks = {
            { glm::vec3(0.10f, 0.20f, 0.0f), glm::vec3(0.50f, 0.80f, 0.60f), glm::vec3(0.0f), 0.035f }
        };
        Lagrangian3dPara::fountain.enable = false;
        Lagrangian3dPara::fountain.maxParticleNum = 8000;
    }

	/**
	 * 默认构造函数
	 */
	InspectorView::InspectorView()
	{
		// 默认构造函数
	}

	/**
	 * 构造函数
	 * @param window GLFW窗口
	 */
	InspectorView::InspectorView(GLFWwindow *window)
	{
		// 保存窗口指针并初始化
		this->window = window;
		showID = false;
	}

	/**
	 * 显示检视器视图
	 * 显示模拟方法选择、控制按钮和参数编辑界面
	 */
	void InspectorView::display()
	{
		// 创建检视器窗口
		ImGui::Begin("Inspector", NULL, ImGuiWindowFlags_NoCollapse);

		// 设置UI样式
		ImGui::PushItemWidth(200);
		ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(20.0f, 7.0f));

		// 显示模拟方法选择下拉框
		ImGui::Text("Simulation Method:");
		if (ImGui::BeginCombo("methods", Manager::getInstance().getMethod() == NULL ? NULL : Manager::getInstance().getMethod()->description))
		{
			// 列出所有可用的模拟方法
			for (int i = 0; i < methodComponents.size(); i++)
			{
				bool is_selected = (Manager::getInstance().getMethod() == methodComponents[i]);
				if (ImGui::Selectable(methodComponents[i]->description, is_selected))
				{
					// 切换模拟方法
					if (Manager::getInstance().getMethod() != methodComponents[i])
					{
						if (Manager::getInstance().getMethod() != NULL)
						{
							Manager::getInstance().getMethod()->shutDown();
						}
						Manager::getInstance().setMethod(methodComponents[i]);
						Manager::getInstance().getMethod()->init();
						Manager::getInstance().getSceneView()->texture = -1;
					}
				}
				if (is_selected)
					ImGui::SetItemDefaultFocus();
			}
			ImGui::EndCombo();
		}

		// 显示控制按钮
		ImGui::SetNextItemWidth(300);
		if (ImGui::Button(simulating ? "Stop" : "Continue"))
		{
			simulating = !simulating;
			if (simulating)
			{
				Glb::Logger::getInstance().addLog("Simulating...");
			}
			else
			{
				Glb::Logger::getInstance().addLog("Stopped.");
			}
		}

		if (ImGui::Button("Rerun"))
		{
			glfwMakeContextCurrent(window);

			Manager::getInstance().getMethod()->init();

			simulating = false;
			Manager::getInstance().getSceneView()->texture = -1;
			Glb::Logger::getInstance().addLog("Rerun succeeded.");
		}

		ImGui::Separator();

		if (Manager::getInstance().getMethod() == NULL)
		{
			ImGui::Text("Please select a simulation method.");
		}
		else
		{
			int intStep = 1;
			float floatStep1 = 0.1;
			float floatStep3 = 0.001;
			double doubleStep4 = 0.0001;

			switch (Manager::getInstance().getMethod()->id)
			{
			// lagrangian 2d
			case 0:
				ImGui::Text("Particle System:");	
				ImGui::InputScalar("Scale", ImGuiDataType_Float, &Lagrangian2dPara::scale, &floatStep1, NULL);
				ImGui::Text("---------------------------------");
				for (int i = 0; i < Lagrangian2dPara::fluidBlocks.size(); i++) {
					ImGui::Text(("Fluid Block " + std::to_string(i)).c_str());
					ImGui::PushID(i);
					ImGui::SameLine();
					if (ImGui::Button("delete")) {
						Lagrangian2dPara::fluidBlocks.erase(Lagrangian2dPara::fluidBlocks.begin() + i);
						i--;
					}
					else{
						ImGui::InputFloat2("lower corner", &Lagrangian2dPara::fluidBlocks[i].lowerCorner.x);
						ImGui::InputFloat2("upper corner", &Lagrangian2dPara::fluidBlocks[i].upperCorner.x);
						ImGui::InputFloat2("init velocity", &Lagrangian2dPara::fluidBlocks[i].initVel.x);
						ImGui::InputScalar("particle space", ImGuiDataType_Float, &Lagrangian2dPara::fluidBlocks[i].particleSpace, &floatStep3, NULL);
					}
					ImGui::PopID();
					ImGui::Text("---------------------------------");
				}

				if (ImGui::Button("add fluid block")) {
					Lagrangian2dPara::fluidBlocks.push_back(Lagrangian2dPara::FluidBlock({}));
				}

				ImGui::Text("note: Please rerun after setting");

				ImGui::Text("Scene presets:");
				if (ImGui::Button("Fountain")) { set2dFountainPreset(); reloadSceneAfterPreset(window, "2D fountain preset loaded."); }
				ImGui::SameLine();
				if (ImGui::Button("Static")) { set2dStaticPreset(); reloadSceneAfterPreset(window, "2D static column preset loaded."); }
				ImGui::SameLine();
				if (ImGui::Button("Dam break")) { set2dDamPreset(); reloadSceneAfterPreset(window, "2D dam break preset loaded."); }

				ImGui::Spacing();
				ImGui::Separator();
				ImGui::Spacing();

				// 喷泉发射器参数：修改后立即生效，无需 Rerun
				ImGui::Text("Fountain (emitter):");
				ImGui::PushItemWidth(200);
				ImGui::Checkbox("Enable", &Lagrangian2dPara::fountain.enable);
				ImGui::SliderFloat("Jet speed", &Lagrangian2dPara::fountain.speed, 1.0f, 12.0f);
				ImGui::SliderFloat("Emit rate", &Lagrangian2dPara::fountain.rate, 100.0f, 2000.0f);
				ImGui::SliderFloat("Nozzle width", &Lagrangian2dPara::fountain.width, 0.02f, 0.30f);
				ImGui::SliderFloat("Nozzle y", &Lagrangian2dPara::fountain.position.y, -0.99f, -0.50f);
				ImGui::SliderFloat("Spread", &Lagrangian2dPara::fountain.spread, 0.0f, 0.60f);
				ImGui::PopItemWidth();
				ImGui::PushItemWidth(150);
				ImGui::InputScalar("Max particles", ImGuiDataType_S32, &Lagrangian2dPara::fountain.maxParticleNum, &intStep, NULL);
				ImGui::PopItemWidth();

				ImGui::Spacing();
				ImGui::Separator();
				ImGui::Spacing();

				ImGui::Text("Physical Parameters:");
				ImGui::PushItemWidth(200);
				ImGui::SliderFloat("Gravity.X", &Lagrangian2dPara::gravityX, -20.0f, 20.0f);
				ImGui::SliderFloat("Gravity.Y", &Lagrangian2dPara::gravityY, -20.0f, 20.0f);
				ImGui::SliderFloat("Density", &Lagrangian2dPara::density, 500.0f, 1500.0f);
				ImGui::SliderFloat("Stiffness", &Lagrangian2dPara::stiffness, 10.0f, 100.0f);
				ImGui::SliderFloat("Viscosity", &Lagrangian2dPara::viscosity, 0.01f, 0.05f);
				ImGui::PopItemWidth();

				ImGui::Spacing();
				ImGui::Separator();
				ImGui::Spacing();

				ImGui::Text("Renderer:");
				ImGui::PushItemWidth(200);
				ImGui::Combo("2D render", &Lagrangian2dPara::renderMode, "Particles\0Metaballs\0Screen-space fluid\0");
				ImGui::PopItemWidth();

				ImGui::Spacing();
				ImGui::Separator();
				ImGui::Spacing();

				ImGui::Text("Solver:");
				ImGui::SliderFloat("Delta Time", &Lagrangian2dPara::dt, 0.0f, 0.003f, "%.5f");
				ImGui::PushItemWidth(150);
				ImGui::InputScalar("Substep", ImGuiDataType_S32, &Lagrangian2dPara::substep, &intStep, NULL);
				ImGui::InputScalar("Velocity Attenuation", ImGuiDataType_Float, &Lagrangian2dPara::velocityAttenuation, &floatStep1, NULL);
				ImGui::InputScalar("Max Velocity", ImGuiDataType_Float, &Lagrangian2dPara::maxVelocity, &floatStep1, NULL);
				ImGui::PopItemWidth();

				break;
			// eulerian 2d
			case 1:

				ImGui::Text("MAC grid:");
				ImGui::PushItemWidth(150);
				ImGui::InputScalar("Dim.x", ImGuiDataType_S32, &Eulerian2dPara::theDim2d[0], &intStep, NULL);
				ImGui::InputScalar("Dim.y", ImGuiDataType_S32, &Eulerian2dPara::theDim2d[1], &intStep, NULL);
				ImGui::PopItemWidth();

				ImGui::Checkbox("Add Solid", &Eulerian2dPara::addSolid);
				ImGui::Text("---------------------------------");
				for (int i = 0; i < Eulerian2dPara::source.size(); i++) {
					ImGui::Text(("source grid " + std::to_string(i)).c_str());
					ImGui::PushID(i);
					ImGui::SameLine();
					if (ImGui::Button("delete")) {
						Eulerian2dPara::source.erase(Eulerian2dPara::source.begin() + i);
						i--;
					}
					else {
						ImGui::InputInt2("position(x,y)", &Eulerian2dPara::source[i].position.x);
						ImGui::InputFloat2("velocity(x,y)", &Eulerian2dPara::source[i].velocity.x);
						ImGui::InputScalar("density", ImGuiDataType_Float, &Eulerian2dPara::source[i].density, &floatStep1, NULL);
						ImGui::InputScalar("temperature", ImGuiDataType_Float, &Eulerian2dPara::source[i].temp, &floatStep1, NULL);
					}
					ImGui::PopID();
					ImGui::Text("---------------------------------");
				}

				if (ImGui::Button("add source grid")) {
					Eulerian2dPara::source.push_back(Eulerian2dPara::SourceSmoke({}));
				}

				ImGui::Text("note: Please rerun after setting");
				ImGui::Separator();

				ImGui::Text("Physical Parameters:");
				ImGui::PushItemWidth(200);
				ImGui::SliderFloat("Air Density", &Eulerian2dPara::airDensity, 0.10f, 3.0f);
				ImGui::SliderFloat("Ambient Temperature", &Eulerian2dPara::ambientTemp, 0.0f, 50.0f);
				ImGui::SliderFloat("Boussinesq Alpha", &Eulerian2dPara::boussinesqAlpha, 0.0f, 1000.0f);
				ImGui::SliderFloat("Boussinesq Beta", &Eulerian2dPara::boussinesqBeta, 0.0f, 5000.0f);
				ImGui::PopItemWidth();

				ImGui::Separator();

				ImGui::Text("Solver:");
				ImGui::SliderFloat("Delta Time", &Eulerian2dPara::dt, 0.0f, 0.1f, "%.5f");
				ImGui::PushItemWidth(150);
				ImGui::PopItemWidth();

				ImGui::Separator();

				ImGui::Text("Renderer:");
				ImGui::RadioButton("Pixel", &Eulerian2dPara::drawModel, 0);
				ImGui::RadioButton("Grid", &Eulerian2dPara::drawModel, 1);
				ImGui::SliderFloat("Contrast", &Eulerian2dPara::contrast, 0.0f, 3.0f);

				break;
			// lagrangian 3d
			case 2:
				ImGui::Text("Camera:");
				ImGui::PushItemWidth(250);
				ImGui::InputFloat3("Position", &Glb::Camera::getInstance().mPosition.x);
				ImGui::InputScalar("Fov", ImGuiDataType_Float, &Glb::Camera::getInstance().fovyDeg, &floatStep1, NULL);
				ImGui::InputScalar("Aspect", ImGuiDataType_Float, &Glb::Camera::getInstance().aspect, &floatStep1, NULL);
				ImGui::InputScalar("Near", ImGuiDataType_Float, &Glb::Camera::getInstance().nearPlane, &floatStep1, NULL);
				ImGui::InputScalar("Far", ImGuiDataType_Float, &Glb::Camera::getInstance().farPlane, &floatStep1, NULL);
				ImGui::InputScalar("Yaw", ImGuiDataType_Float, &Glb::Camera::getInstance().mYaw, &floatStep1, NULL);
				ImGui::InputScalar("Pitch", ImGuiDataType_Float, &Glb::Camera::getInstance().mPitch, &floatStep1, NULL);
				ImGui::PopItemWidth();
				Glb::Camera::getInstance().UpdateView();

				ImGui::Separator();

				ImGui::Text("Particle System:");
				ImGui::InputScalar("Scale", ImGuiDataType_Float, &Lagrangian3dPara::scale, &floatStep1, NULL);
				ImGui::Text("---------------------------------");
				for (int i = 0; i < Lagrangian3dPara::fluidBlocks.size(); i++) {
					ImGui::Text(("Fluid Block " + std::to_string(i)).c_str());
					ImGui::PushID(i);
					ImGui::SameLine();
					if (ImGui::Button("delete")) {
						Lagrangian3dPara::fluidBlocks.erase(Lagrangian3dPara::fluidBlocks.begin() + i);
						i--;
					}
					else {
						ImGui::InputFloat3("lower corner", &Lagrangian3dPara::fluidBlocks[i].lowerCorner.x);
						ImGui::InputFloat3("upper corner", &Lagrangian3dPara::fluidBlocks[i].upperCorner.x);
						ImGui::InputFloat3("init velocity", &Lagrangian3dPara::fluidBlocks[i].initVel.x);
						ImGui::InputScalar("particle space", ImGuiDataType_Float, &Lagrangian3dPara::fluidBlocks[i].particleSpace, &floatStep3, NULL);
					}
					ImGui::PopID();
					ImGui::Text("---------------------------------");
				}

				if (ImGui::Button("add fluid block")) {
					Lagrangian3dPara::fluidBlocks.push_back(Lagrangian3dPara::FluidBlock({}));
				}

				ImGui::Text("note: Please rerun after setting");

				ImGui::Text("Scene presets:");
				if (ImGui::Button("Fountain")) { set3dFountainPreset(); reloadSceneAfterPreset(window, "3D fountain preset loaded."); }
				ImGui::SameLine();
				if (ImGui::Button("Static")) { set3dStaticPreset(); reloadSceneAfterPreset(window, "3D static block preset loaded."); }
				ImGui::SameLine();
				if (ImGui::Button("Dam break")) { set3dDamPreset(); reloadSceneAfterPreset(window, "3D dam break preset loaded."); }

				ImGui::Spacing();
				ImGui::Separator();
				ImGui::Spacing();

				// 3D 喷泉发射器参数：修改后立即生效，无需 Rerun
				ImGui::Text("Fountain (emitter):");
				ImGui::PushItemWidth(200);
				ImGui::Checkbox("Enable", &Lagrangian3dPara::fountain.enable);
				ImGui::SliderFloat("Jet speed", &Lagrangian3dPara::fountain.speed, 0.5f, 10.0f);
				ImGui::SliderFloat("Emit rate", &Lagrangian3dPara::fountain.rate, 100.0f, 3000.0f);
				ImGui::SliderFloat("Nozzle radius", &Lagrangian3dPara::fountain.radius, 0.005f, 0.100f);
				ImGui::SliderFloat("Spread", &Lagrangian3dPara::fountain.spread, 0.0f, 0.40f);
				ImGui::PopItemWidth();
				ImGui::PushItemWidth(150);
				ImGui::InputScalar("Max particles", ImGuiDataType_S32, &Lagrangian3dPara::fountain.maxParticleNum, &intStep, NULL);
				ImGui::PopItemWidth();

				ImGui::Spacing();
				ImGui::Separator();
				ImGui::Spacing();

				ImGui::Text("Renderer:");
				ImGui::PushItemWidth(200);
				ImGui::Combo("3D render", &Lagrangian3dPara::renderMode, "Points\0Lit spheres\0Screen-space fluid\0");
				ImGui::PopItemWidth();

				ImGui::Spacing();
				ImGui::Separator();
				ImGui::Spacing();

				ImGui::Text("Solver:");
				ImGui::SliderFloat("Delta Time", &Lagrangian3dPara::dt, 0.0f, 0.005f, "%.5f");
				ImGui::PushItemWidth(150);
				ImGui::InputScalar("Substep", ImGuiDataType_S32, &Lagrangian3dPara::substep, &intStep, NULL);
				ImGui::InputScalar("Velocity Attenuation", ImGuiDataType_Float, &Lagrangian3dPara::velocityAttenuation, &floatStep1, NULL);
				ImGui::InputScalar("Max Velocity", ImGuiDataType_Float, &Lagrangian3dPara::maxVelocity, &floatStep1, NULL);
				ImGui::PopItemWidth();

				ImGui::Separator();

				ImGui::Text("Physical Parameters:");
				ImGui::SliderFloat("Gravity.x", &Lagrangian3dPara::gravityX, -20.0f, 20.0f);
				ImGui::SliderFloat("Gravity.y", &Lagrangian3dPara::gravityY, -20.0f, 20.0f);
				ImGui::SliderFloat("Gravity.z", &Lagrangian3dPara::gravityZ, -20.0f, 20.0f);
				ImGui::SliderFloat("Density", &Lagrangian3dPara::density, 100.0f, 2000.0f);
				ImGui::SliderFloat("Stiffness", &Lagrangian3dPara::stiffness, 10.0f, 50.0f);
				ImGui::SliderFloat("Viscosity", &Lagrangian3dPara::viscosity, 0.0f, 0.0006f, "%.5f");

				break;
			// eulerian 3d
			case 3:
				ImGui::Text("Camera:");
				ImGui::InputFloat3("Position", &Glb::Camera::getInstance().mPosition.x);
				ImGui::InputScalar("Fov", ImGuiDataType_Float, &Glb::Camera::getInstance().fovyDeg, &floatStep1, NULL);
				ImGui::InputScalar("Aspect", ImGuiDataType_Float, &Glb::Camera::getInstance().aspect, &floatStep1, NULL);
				ImGui::InputScalar("Near", ImGuiDataType_Float, &Glb::Camera::getInstance().nearPlane, &floatStep1, NULL);
				ImGui::InputScalar("Far", ImGuiDataType_Float, &Glb::Camera::getInstance().farPlane, &floatStep1, NULL);
				ImGui::InputScalar("Yaw", ImGuiDataType_Float, &Glb::Camera::getInstance().mYaw, &floatStep1, NULL);
				ImGui::InputScalar("Pitch", ImGuiDataType_Float, &Glb::Camera::getInstance().mPitch, &floatStep1, NULL);
				Glb::Camera::getInstance().UpdateView();

				ImGui::Separator();

				ImGui::Text("MAC grid:");
				ImGui::PushItemWidth(150);
				ImGui::InputScalar("Dim.x", ImGuiDataType_S32, &Eulerian3dPara::theDim3d[0], &intStep, NULL);
				ImGui::InputScalar("Dim.y", ImGuiDataType_S32, &Eulerian3dPara::theDim3d[1], &intStep, NULL);
				ImGui::InputScalar("Dim.z", ImGuiDataType_S32, &Eulerian3dPara::theDim3d[2], &intStep, NULL);
				ImGui::PopItemWidth();

				ImGui::Checkbox("Add Solid", &Eulerian3dPara::addSolid);
				ImGui::Text("---------------------------------");
				for (int i = 0; i < Eulerian3dPara::source.size(); i++) {
					ImGui::Text(("source grid " + std::to_string(i)).c_str());
					ImGui::PushID(i);
					ImGui::SameLine();
					if (ImGui::Button("delete")) {
						Eulerian3dPara::source.erase(Eulerian3dPara::source.begin() + i);
						i--;
					}
					else {
						ImGui::InputInt3("position(x,y,z)", &Eulerian3dPara::source[i].position.x);
						ImGui::InputFloat3("velocity(x,y,z)", &Eulerian3dPara::source[i].velocity.x);
						ImGui::InputScalar("density", ImGuiDataType_Float, &Eulerian3dPara::source[i].density, &floatStep1, NULL);
						ImGui::InputScalar("temperature", ImGuiDataType_Float, &Eulerian3dPara::source[i].temp, &floatStep1, NULL);
					}
					ImGui::PopID();
					ImGui::Text("---------------------------------");
				}

				if (ImGui::Button("add source grid")) {
					Eulerian3dPara::source.push_back(Eulerian3dPara::SourceSmoke({}));
				}

				ImGui::Text("note: Please rerun after setting");
				ImGui::Separator();


				ImGui::Text("Renderer:");

				ImGui::RadioButton("Pixel", &Eulerian3dPara::drawModel, 0);
				ImGui::RadioButton("Grid", &Eulerian3dPara::drawModel, 1);

				ImGui::SliderFloat("Contrast", &Eulerian3dPara::contrast, 0.0f, 3.0f);

				ImGui::Checkbox("One Sheet", &Eulerian3dPara::oneSheet);
				ImGui::Checkbox("X-Y", &Eulerian3dPara::xySheetsON);
				ImGui::Checkbox("Y-Z", &Eulerian3dPara::yzSheetsON);
				ImGui::Checkbox("X-Z", &Eulerian3dPara::xzSheetsON);
				if (Eulerian3dPara::oneSheet)
				{
					if (Eulerian3dPara::xySheetsON)
					{
						ImGui::SliderFloat("Distance Z", &Eulerian3dPara::distanceZ, 0.0f, 1.0f);
					}
					if (Eulerian3dPara::yzSheetsON)
					{
						ImGui::SliderFloat("Distance X", &Eulerian3dPara::distanceX, 0.0f, 1.0f);
					}
					if (Eulerian3dPara::xzSheetsON)
					{
						ImGui::SliderFloat("Distance Y", &Eulerian3dPara::distanceY, 0.0f, 1.0f);
					}
				}
				else
				{
					ImGui::InputScalar("X-Y Sheets", ImGuiDataType_S32, &Eulerian3dPara::xySheetsNum, &intStep, NULL);
					ImGui::InputScalar("Y-Z Sheets", ImGuiDataType_S32, &Eulerian3dPara::yzSheetsNum, &intStep, NULL);
					ImGui::InputScalar("X-Z Sheets", ImGuiDataType_S32, &Eulerian3dPara::xzSheetsNum, &intStep, NULL);
				}

				ImGui::Separator();

				ImGui::Text("Solver:");
				ImGui::PushItemWidth(150);
				ImGui::SliderFloat("Delta Time", &Eulerian3dPara::dt, 0.0f, 0.1f, "%.5f");
				ImGui::PopItemWidth();

				ImGui::Separator();

				ImGui::Text("Physical Parameters:");
				ImGui::SliderFloat("Air Density", &Eulerian3dPara::airDensity, 0.10f, 3.0f);
				ImGui::SliderFloat("Ambient Temperature", &Eulerian3dPara::ambientTemp, 0.0f, 50.0f);
				ImGui::SliderFloat("Boussinesq Alpha", &Eulerian3dPara::boussinesqAlpha, 0.0f, 1000.0f);
				ImGui::SliderFloat("Boussinesq Beta", &Eulerian3dPara::boussinesqBeta, 0.0f, 5000.0f);
				break;

			case 4:
				// TODO(optional)
				// add other method's parameters

				break;
			}



			if (!Glb::Timer::getInstance().empty())
			{
				ImGui::Separator();
				ImGui::Text("Timing:");
				ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.0f, 0.8f, 1.0f, 1.0f));
				ImGui::Text(Glb::Timer::getInstance().currentStatus().c_str());
				ImGui::PopStyleColor();
			}
		}

		ImGui::PopStyleVar();
		ImGui::PopItemWidth();

		ImGui::End();
	}
}