#include "ViewportPanel.h"

#include "EditorApp.h"
#include "Utils/EditorConfig.h"
#include "Utils/EditorIcons.h"

#include <Paradox.h>
#include <Paradox/ImGui/ImGuiUtils.h>
#include <imgui.h>
#include <ImGuizmo.h>

namespace Paradox
{
	ViewportPanel::ViewportPanel()
		: Panel("Viewport"), m_AppRef((EditorApp&)Application::Get())
	{
		m_AppRef.GetCamera().RecalculateView();
		ImGuizmo::GetStyle().TranslationLineThickness = 8.0f;
		ImGuizmo::GetStyle().TranslationLineArrowSize = 12.f;
		ImGuizmo::GetStyle().RotationOuterLineThickness = 6.f;
		ImGuizmo::GetStyle().RotationLineThickness = 4.0f;
		ImGuizmo::GetStyle().ScaleLineThickness = 8.0f;
		ImGuizmo::GetStyle().ScaleLineCircleSize = 12.0f;

		m_PlayIcon = m_AppRef.GetEditorAssetManager()->GetAsset<Texture2D>(UUID(ICON_PLAY));
		m_StopIcon = m_AppRef.GetEditorAssetManager()->GetAsset<Texture2D>(UUID(ICON_STOP));
		m_SettingsIcon = m_AppRef.GetEditorAssetManager()->GetAsset<Texture2D>(UUID(ICON_SETTINGS));
		m_TranslateIcon = m_AppRef.GetEditorAssetManager()->GetAsset<Texture2D>(UUID(ICON_TRANSLATE));
		m_RotateIcon = m_AppRef.GetEditorAssetManager()->GetAsset<Texture2D>(UUID(ICON_ROTATE));
		m_ScaleIcon = m_AppRef.GetEditorAssetManager()->GetAsset<Texture2D>(UUID(ICON_SCALE));
	}

	void ViewportPanel::OnImGuiRender(bool* opened, float deltaTime)
	{
		PX_PROFILE_FUNCTION();
		ImGui::SetNextWindowSizeConstraints(ImVec2(640.f, 480.f), ImVec2(FLT_MAX, FLT_MAX));
		ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2{ 0, 0 });
		if (!ImGui::Begin("Viewport"))
		{
			ImGui::End();
			ImGui::PopStyleVar();
			m_CameraActive = false;
			m_OldCameraActive = false;
			return;
		}
		ImGuizmo::SetDrawlist();

		bool windowHovered = ImGui::IsWindowHovered();

		auto viewportMinRegion = ImGui::GetWindowContentRegionMin();
		auto viewportMaxRegion = ImGui::GetWindowContentRegionMax();
		auto viewportOffset = ImGui::GetWindowPos();
		m_ViewportBounds[0] = { viewportMinRegion.x + viewportOffset.x, viewportMinRegion.y + viewportOffset.y };
		m_ViewportBounds[1] = { viewportMaxRegion.x + viewportOffset.x, viewportMaxRegion.y + viewportOffset.y };
		ImGuizmo::SetRect(m_ViewportBounds[0].x, m_ViewportBounds[0].y, m_ViewportBounds[1].x - m_ViewportBounds[0].x, m_ViewportBounds[1].y - m_ViewportBounds[0].y);
		ImVec2 viewportPanelSize = ImGui::GetContentRegionAvail();
		m_ViewportSize = { viewportPanelSize.x, viewportPanelSize.y };
		m_WindowDockID = ImGui::GetWindowDockID();

		ImVec2 uv0, uv1;
		if (GraphicsContext::GetGraphicsAPI() == GraphicsAPIType::OpenGL)
		{
			uv0 = ImVec2(0, 1);
			uv1 = ImVec2(1, 0);
		}
		else
		{
			uv0 = ImVec2(0, 0);
			uv1 = ImVec2(1, 1);
		}

		ImGuiUtils::Image(m_AppRef.GetCompositeFramebuffer()->GetAttachmentImage(0), viewportPanelSize, { 1, 1, 1, 1 }, uv0, uv1);
		DrawPlay();
		DrawSettings();

		const bool isPlayStopped = SceneManager::Get().GetSceneState() == SceneState::Stopped;
		if (isPlayStopped)
		{
			bool mousePressed = Input::IsMousePressed(Mouse::Button1);
			if (!mousePressed)
				m_CameraActive = false;
			else if (!m_CameraActive && windowHovered)
				m_CameraActive = true;

			if (m_CameraActive)
			{
				if (!m_OldCameraActive)
					m_AppRef.GetCamera().ResetDelta();
				m_AppRef.GetCamera().UpdateInput(deltaTime);
			}
			Input::SetMouseCursorMode(m_CameraActive ? Input::CursorMode::Locked : Input::CursorMode::Default);
		}
		else
		{
			ImGui::PushFont(ImGui::GetIO().Fonts->Fonts[1]);
			ImGui::GetWindowDrawList()->AddText(ImVec2(m_ViewportBounds[0].x + 8.0f, m_ViewportBounds[0].y + 8.0f),
				IM_COL32(247, 242, 165, 255), "Changes in the Scene will not be saved in Play Mode");
			ImGui::PopFont();
		}

		Entity selectedEntity = m_AppRef.GetSelectedEntity();
		if (selectedEntity.IsValid() && isPlayStopped)
		{
			TransformComponent& transformComp = selectedEntity.GetComponent<TransformComponent>();
			glm::mat4 entityTransform = transformComp.GetTransform();

			glm::mat4 cameraProj = m_AppRef.GetCamera().GetProjection();

			if (GraphicsContext::GetGraphicsAPI() == GraphicsAPIType::Vulkan)
				cameraProj[1][1] *= -1.0f;

			bool snap = Input::IsKeyPressed(Keyboard::LeftControl);
			const EditorConfigProperties editorProps = EditorConfig::GetProperties();
			float snapValues[3] = { editorProps.gizmoSnap, editorProps.gizmoSnap, editorProps.gizmoSnap };
			ImGuizmo::OPERATION gizmoMode = m_GizmoMode == 0 ? ImGuizmo::TRANSLATE : m_GizmoMode == 1 ? ImGuizmo::ROTATE : ImGuizmo::SCALE;
			ImGuizmo::Manipulate(glm::value_ptr(m_AppRef.GetCamera().GetView()), glm::value_ptr(cameraProj), gizmoMode, ImGuizmo::LOCAL, glm::value_ptr(entityTransform), nullptr, snap ? snapValues : nullptr);

			if (ImGuizmo::IsUsing())
			{
				glm::vec3 translation, rotation, scale;
				ImGuizmo::DecomposeMatrixToComponents(glm::value_ptr(entityTransform), glm::value_ptr(translation), glm::value_ptr(rotation), glm::value_ptr(scale));
				transformComp.position = translation;
				transformComp.rotation = glm::radians(rotation);
				transformComp.scale = scale;
			}
		}
		ImGui::End();
		ImGui::PopStyleVar();

		m_AppRef.GetCamera().RecalculateView();
		m_OldCameraActive = m_CameraActive;
	}

	void ViewportPanel::OnEvent(Event& event)
	{
		EventDispatcher dispatcher(event);
		dispatcher.Dispatch<KeyPressEvent>(PX_BIND_FN(ViewportPanel::OnInput));
	}

	void ViewportPanel::DrawPlay()
	{
		ImGuiWindowFlags windowFlags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoDocking | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoMove;
		ImVec2 padding = ImGui::GetStyle().WindowPadding;
		const ImVec2 buttonSize = { 16.f, 16.f };

		ImGui::SetNextWindowPos({ m_ViewportBounds[1].x / 2.f + buttonSize.x, m_ViewportBounds[0].y + ImGui::GetStyle().ItemSpacing.x }, ImGuiCond_Always, ImVec2(1.f, 0.f));
		ImGui::SetNextWindowBgAlpha(0.35f);
		ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, { 4.f, 4.f });

		ImGui::Begin("ViewportPlayButtons", nullptr, windowFlags);
		ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.f, 0.f, 0.f, 0.f));
		ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.1f, 0.1f, 0.1f, 0.1f));
		ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.3f, 0.3f, 0.3f, 0.3f));

		ImVec2 buttonMin = ImGui::GetItemRectMin();

		const bool isPlaying = SceneManager::Get().GetSceneState() == SceneState::Playing;
		if (ImGuiUtils::IconButton("ViewportPlay", isPlaying ? m_StopIcon : m_PlayIcon, buttonSize))
		{
			if (isPlaying)
				m_AppRef.EndPlay();
			else
				m_AppRef.BeginPlay();
		}
		ImGuiUtils::Tooltip(isPlaying ? "Stop" : "Play");

		ImGui::PopStyleVar(); // Pop WindowPadding 4
		ImGui::PopStyleColor(3);
		ImGui::End();
	}

	void ViewportPanel::DrawSettings()
	{
		EditorConfigProperties& props = EditorConfig::GetProperties();
		ImGuiWindowFlags windowFlags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoDocking | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoMove;
		ImVec2 padding = ImGui::GetStyle().WindowPadding;
		const ImVec2 buttonSize = { 16.f, 16.f };
		const ImVec4 whiteColor = { 1.f, 1.f, 1.f, 1.f };
		const ImVec4 selectedColor = { 0.5f, 0.5f, 0.5f, 1.f };

		ImGui::SetNextWindowPos({ m_ViewportBounds[1].x - ImGui::GetStyle().ItemSpacing.x, m_ViewportBounds[0].y + ImGui::GetStyle().ItemSpacing.x }, ImGuiCond_Always, ImVec2(1.f, 0.f));
		ImGui::SetNextWindowBgAlpha(0.35f);
		ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, { 4.f, 4.f });

		ImGui::Begin("ViewportSettingsButtons", nullptr, windowFlags);
		ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.f, 0.f, 0.f, 0.f));
		ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.1f, 0.1f, 0.1f, 0.1f));
		ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.3f, 0.3f, 0.3f, 0.3f));
		if (ImGuiUtils::IconButton("ViewportSettings", m_SettingsIcon))
			ImGui::OpenPopup("ViewportSettingsPopup");
		ImGuiUtils::Tooltip("Viewport Settings");

		ImVec2 buttonMin = ImGui::GetItemRectMin();

		if (ImGuiUtils::IconButton("ViewportTranslate", m_TranslateIcon, buttonSize, m_GizmoMode == 0 ? selectedColor : whiteColor))
			m_GizmoMode = 0;
		ImGuiUtils::Tooltip("Translate");

		if (ImGuiUtils::IconButton("ViewportRotate", m_RotateIcon, buttonSize, m_GizmoMode == 1 ? selectedColor : whiteColor))
			m_GizmoMode = 1;
		ImGuiUtils::Tooltip("Rotate");

		if (ImGuiUtils::IconButton("ViewportScale", m_ScaleIcon, buttonSize, m_GizmoMode == 2 ? selectedColor : whiteColor))
			m_GizmoMode = 2;
		ImGuiUtils::Tooltip("Scale");

		ImGui::SetNextWindowPos({ buttonMin.x - ImGui::GetStyle().ItemSpacing.x, buttonMin.y - ImGui::GetStyle().WindowPadding.y }, ImGuiCond_Appearing, { 1.f, 0.f });
		ImGui::PopStyleVar(2); // Pop WindowPadding 4 and 0

		if (ImGui::BeginPopup("ViewportSettingsPopup"))
		{
			ImGui::PushFont(ImGui::GetIO().Fonts->Fonts[1], ImGui::GetFontSize() * 1.2f);
			ImGui::TextUnformatted("Viewport Settings");
			ImGui::PopFont();
			ImGui::Separator();
			ImGui::PushFont(ImGui::GetIO().Fonts->Fonts[1]);
			ImGui::TextUnformatted("Editor Camera");
			ImGui::PopFont();
			ImGui::DragFloat3("Position", glm::value_ptr(m_AppRef.GetCamera().GetPosition()), 0.01f);
			ImGui::DragFloat3("Rotation", glm::value_ptr(m_AppRef.GetCamera().GetRotation()), 0.01f);

			if (ImGui::DragFloat("Speed", &props.cameraSpeed, 0.01f))
				m_AppRef.GetCamera().SetSpeed(props.cameraSpeed);
			
			ImGui::Dummy({ 0.f, 10.f });
			ImGui::PushFont(ImGui::GetIO().Fonts->Fonts[1]);
			ImGui::TextUnformatted("Gizmo");
			ImGui::PopFont();
			ImGui::SliderFloat("Snap Value", &props.gizmoSnap, 0.1f, 10.f, "%.1f");
			ImGuiUtils::HelpMarker("The Gizmo will snap to these values if LCTRL is held down.");

			ImGui::Dummy({ 0.f, 10.f });
			ImGui::PushFont(ImGui::GetIO().Fonts->Fonts[1]);
			ImGui::TextUnformatted("Grid");
			ImGui::PopFont();
			ImGui::Checkbox("Draw Grid", &props.drawGrid);
			ImGui::DragFloat("Scale", &props.gridScale);
			ImGui::DragFloat("Size", &props.gridSize, 0.01f, 0.01f, 1.f);
			ImGui::ColorEdit4("Color", glm::value_ptr(props.gridColor));
			ImGui::EndPopup();
		}
		ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, padding);
		
		ImGui::PopStyleColor(3);
		ImGui::End();
	}

	bool ViewportPanel::OnInput(KeyPressEvent& event)
	{
		switch (event.GetKeyCode())
		{
		case Keyboard::Z: m_GizmoMode = 0; return true;
		case Keyboard::X: m_GizmoMode = 1; return true;
		case Keyboard::C: m_GizmoMode = 2; return true;
		}
		return false;
	}
}