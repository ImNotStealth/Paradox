#include "EditorApp.h"

#include "Project/Project.h"
#include "Utils/EditorConfig.h"
#include "Panels/Popups/CreateProjectPanel.h"
#include "Panels/Popups/AboutPanel.h"
#include "Panels/Popups/PackageProjectPanel.h"
#include "Panels/Popups/GenerateScriptSolutionPanel.h"
#include "Panels/Popups/CompileScriptsPanel.h"
#ifdef PX_PLATFORM_LINUX
#include "Platform/Linux/ParseDumpPanel.h"
#include "Platform/Linux/PackageProjectVitaPanel.h"
#endif

#include <Paradox/Assets/Metadata/SceneMetadata.h>
#include <Paradox/Core/FileSystem.h>
#include <ImGuizmo.h>

namespace Paradox
{
	EditorApp::EditorApp(const WindowCreateProperties& windowProps, CommandLineParser args)
		: Application(windowProps, args)
	{
		ImGui::SetCurrentContext((ImGuiContext*)GetImGuiContext());
		ImGuizmo::SetImGuiContext((ImGuiContext*)GetImGuiContext());

		//Editor
		const std::filesystem::path editorAssetPath = std::filesystem::current_path() / "Assets";
		m_EditorAssetManager = CreateShared<EditorAssetManager>(editorAssetPath);
		m_EditorAssetManager->ScanPath(editorAssetPath, true);
		m_PanelManager.RegisterPanels();
		m_ViewportPanel = CreateUnique<ViewportPanel>();

		Shared<Shader> shader = Shader::Create("Grid Shader", "Grid.vert", "Grid.frag");
		shader->SetUniformBufferInput(0, m_GridUBS, "GridSettings");
		shader->BakeInput();

		FramebufferProperties framebufferProps = {};
		framebufferProps.width = 1280;
		framebufferProps.height = 720;
		framebufferProps.swapchainTarget = false;
		framebufferProps.attachments = { { ImageFormat::RGBA },{ ImageFormat::Depth32F } };
		framebufferProps.debugName = "Scene Framebuffer";
		m_SceneFramebuffer = Framebuffer::Create(framebufferProps);

		framebufferProps.clear = false;
		framebufferProps.debugName = "Composite Framebuffer";
		framebufferProps.attachments = {
				{ ImageFormat::RGBA,     m_SceneFramebuffer->GetAttachmentImage(0) },
				{ ImageFormat::Depth32F, m_SceneFramebuffer->GetAttachmentImage(1) }
		};
		m_CompositeFramebuffer = Framebuffer::Create(framebufferProps);

		PipelineProperties scenePipelineProps = {};
		scenePipelineProps.shader = shader;
		scenePipelineProps.framebuffer = m_SceneFramebuffer;
		scenePipelineProps.debugName = "Scene Pipeline";
		scenePipelineProps.layout = {
			{ VertexBufferDataType::Float3 },
			{ VertexBufferDataType::Float2 }
		};
		scenePipelineProps.cullMode = CullMode::None;
		m_ScenePipeline = Pipeline::Create(scenePipelineProps);

		struct Vertex
		{
			glm::vec3 pos;
			glm::vec2 texCoord;
		};
		std::vector<Vertex> vertices = {
			{ { -50.0f, 0.0f, -50.0f },{ 0.0f, 1.0f } },
			{ { 50.0f, 0.0f, -50.0f },{ 1.0f, 1.0f } },
			{ { 50.0f, 0.0f, 50.0f },{ 1.0f, 0.0f } },
			{ { -50.0f, 0.0f, 50.0f },{ 0.0f, 0.0f } }
		};
		std::vector<uint32_t> indices = { 0, 1, 2, 2, 3, 0 };
		m_VertexBuffer = VertexBuffer::Create(vertices.data(), (uint32_t)(sizeof(vertices[0]) * vertices.size()), VertexBufferUsage::Static);
		m_IndexBuffer = IndexBuffer::Create(indices.data(), (uint32_t)indices.size(), IndexBufferUsage::Static);

		if (GetCommandLineArgs().HasFlag("project"))
		{
			std::string projectPath = GetCommandLineArgs().GetRequired<std::string>("project");
			Project::SetActive(CreateShared<Project>(projectPath));
		}

		// Maximize the window here instead of in CreateApplication to let the renderer start up (to prevent the white fullscreen)
		GetWindow().Maximize();
		GetWindow().SetWindowColors({ 21.f, 21.f, 21.f }, { 40.f, 40.f, 40.f }, { 255.f, 255.f, 255.f });

		Renderer2D::SetFramebuffer(m_CompositeFramebuffer);
	}

	void EditorApp::OnShutdown()
	{
		PX_INFO("Shutting down Editor.");

		if (m_EditorScene)
		{
			Reference<SceneMetadata> metadata = AssetManager::Get()->GetMetadata<SceneMetadata>(m_EditorScene->GetAssetHandle());
			m_EditorScene->Serialize(metadata->GetMetaPath().replace_extension());
		}

		if (Project::GetActive())
			Project::GetActive()->Serialize();
		Project::SetActive(nullptr); // Unload Project now so AssetManager etc can get destroyed too
		ImGuizmo::SetImGuiContext(nullptr);

		EditorConfig::Serialize();
	}

	void EditorApp::OnEvent(Event& event)
	{
		m_PanelManager.OnEvent(event);

		if (m_ViewportPanel)
			m_ViewportPanel->OnEvent(event);

		if (event.GetEventType() == EventType::WindowResize)
			m_NeedResize = true;

		if (event.GetEventType() == EventType::ProjectChanged && Project::GetActive())
		{
			SetEditorScene(nullptr);

			const ProjectProperties& projectProperties = Project::GetActive()->GetProperties();
			Application::Get().GetWindow().SetTitle("Paradox Editor - " + projectProperties.name);
			if (projectProperties.startScene != UUID::EMPTY && AssetManager::IsValid())
			{
				Reference<EditorScene> scene = AssetManager::Get()->GetAsset<EditorScene>(projectProperties.startScene);
				if (scene)
					SetEditorScene(scene);
				else
					PX_WARN("Failed to open Start Scene: {0}", projectProperties.startScene.ToString());
			}
		}
	}

	void EditorApp::OnUpdate(float deltaTime)
	{
		const FramebufferProperties& fbProps = m_SceneFramebuffer->GetProperties();
		const EditorConfigProperties& editorConfigProps = EditorConfig::GetProperties();
		glm::vec2& viewportSize = m_ViewportPanel->GetViewportSize();
		if (viewportSize.x > 0.0f && viewportSize.y > 0.0f && (fbProps.width != viewportSize.x || fbProps.height != viewportSize.y))
		{
			m_SceneFramebuffer->Resize(viewportSize.x, viewportSize.y);
			m_CompositeFramebuffer->Resize(viewportSize.x, viewportSize.y);
			m_Camera.SetViewportSize(viewportSize.x, viewportSize.y);

			Reference<Scene> activeScene = SceneManager::Get().GetActiveScene();
			if (activeScene)
				activeScene->Resize(viewportSize.x, viewportSize.y);
			m_NeedResize = false;
		}

		GridSettings gridSettings;
		gridSettings.proj = m_Camera.GetViewProjection();
		gridSettings.size = EditorConfig::GetProperties().gridSize;
		gridSettings.scale = EditorConfig::GetProperties().gridScale;
		gridSettings.color = EditorConfig::GetProperties().gridColor;
		m_GridUBS->GetCurrent()->SetData(&gridSettings, sizeof(GridSettings));

		Renderer::BeginRenderPass(m_ScenePipeline);
		if (editorConfigProps.drawGrid && SceneManager::Get().GetSceneState() == SceneState::Stopped)
			Renderer::DrawIndexed(m_VertexBuffer, m_IndexBuffer);
		Renderer::EndRenderPass();

		Renderer2D::BeginFrame();
		switch (SceneManager::Get().GetSceneState())
		{
		case SceneState::Stopped:
			if (m_EditorScene)
				m_EditorScene->UpdateEditor(m_Camera);
			break;
		case SceneState::Playing:
		{
			Reference<Scene> activeScene = SceneManager::Get().GetActiveScene();
			if (activeScene)
				activeScene->Update(deltaTime);
			break;
		}
		}
		Renderer2D::EndFrame();

		if (AssetManager::IsValid())
			AssetManager::Get()->Update();
		m_EditorAssetManager->Update();
	}

	void EditorApp::OnImGuiRender(float deltaTime)
	{
		ImGuizmo::BeginFrame();
		static bool dockspaceOpen = true;
		static ImGuiDockNodeFlags dockspace_flags = ImGuiDockNodeFlags_None;

		// We are using the ImGuiWindowFlags_NoDocking flag to make the parent window not dockable into,
		// because it would be confusing to have two docking targets within each others.
		const ImGuiViewport* viewport = ImGui::GetMainViewport();
		ImGui::SetNextWindowPos(viewport->WorkPos);
		ImGui::SetNextWindowSize(viewport->WorkSize);
		ImGui::SetNextWindowViewport(viewport->ID);
		ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
		ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);

		ImGuiWindowFlags window_flags = ImGuiWindowFlags_MenuBar | ImGuiWindowFlags_NoDocking;
		window_flags |= ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove;
		window_flags |= ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoNavFocus;

		// When using ImGuiDockNodeFlags_PassthruCentralNode, DockSpace() will render our background
		// and handle the pass-thru hole, so we ask Begin() to not render a background.
		if (dockspace_flags & ImGuiDockNodeFlags_PassthruCentralNode)
			window_flags |= ImGuiWindowFlags_NoBackground;

		// Important: note that we proceed even if Begin() returns false (aka window is collapsed).
		// This is because we want to keep our DockSpace() active. If a DockSpace() is inactive,
		// all active windows docked into it will lose their parent and become undocked.
		// We cannot preserve the docking relationship between an active window and an inactive docking, otherwise
		// any change of dockspace/settings would lead to windows being stuck in limbo and never being visible.
		ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
		ImGui::Begin("DockSpace", &dockspaceOpen, window_flags);
		ImGui::PopStyleVar();

		ImGui::PopStyleVar(2);

		// Submit the DockSpace
		ImGuiIO& io = ImGui::GetIO();
		ImGuiStyle& style = ImGui::GetStyle();
		float minWinSizeX = style.WindowMinSize.x;
		style.WindowMinSize.x = 370.0f;
		ImGui::DockSpace(ImGui::GetID("EditorDockSpace"), ImVec2(0.0f, 0.0f), dockspace_flags);
		style.WindowMinSize.x = minWinSizeX;

		if (ImGui::BeginMenuBar())
		{
			RenderMenuBar();
			ImGui::EndMenuBar();
		}

		m_ViewportPanel->OnImGuiRender(nullptr, deltaTime);

		m_PanelManager.OnImGuiRender(deltaTime);

		Reference<Scene> activeScene = SceneManager::Get().GetActiveScene();
		if (activeScene && SceneManager::Get().GetSceneState() == SceneState::Playing)
			activeScene->OnImGuiRender(deltaTime);

		ImGui::End(); //Dockspace

		ImGui::ShowDemoWindow();
	}

	void EditorApp::RenderMenuBar()
	{
		if (ImGui::BeginMenu("Start"))
		{
			ImGui::SeparatorText("Project");
			if (ImGui::MenuItem("Open Project..."))
			{
				std::filesystem::path path = FileSystem::SelectFile("Select Project file", "Paradox Project|*.px");
				if (!path.empty())
					Project::SetActive(CreateShared<Project>(path));
			}

			if (ImGui::MenuItem("Create new Project..."))
				m_PanelManager.OpenPopup<CreateProjectPanel>();

			if (ImGui::MenuItem("Package Project..."))
				m_PanelManager.OpenPopup<PackageProjectPanel>();

			ImGui::SeparatorText("Save");
			if (ImGui::MenuItem("Save Scene"))
				SaveCurrentScene();

			ImGui::Separator();

			if (ImGui::MenuItem("Exit"))
				Application::Get().Stop();

			ImGui::EndMenu();
		}

		m_PanelManager.RenderMenuBar();

		if (ImGui::BeginMenu("Tools"))
		{
			ImGui::SeparatorText("Scripts");
			if (ImGui::MenuItem("Generate Script Solution"))
				m_PanelManager.OpenPopup<GenerateScriptSolutionPanel>();

			if (ImGui::MenuItem("Compile Scripts"))
				m_PanelManager.OpenPopup<CompileScriptsPanel>();

#ifdef PX_PLATFORM_LINUX
			bool enabled = true;
#else
			bool enabled = false;
#endif
			if (!enabled)
				ImGui::BeginDisabled();
			ImGui::SeparatorText("PS Vita");
			if (ImGui::MenuItem("Parse dump..."))
			{
#ifdef PX_PLATFORM_LINUX
				m_PanelManager.OpenPopup<ParseDumpPanel>();
#endif
			}
			if (ImGui::MenuItem("Package Project..."))
			{
#ifdef PX_PLATFORM_LINUX
				m_PanelManager.OpenPopup<PackageProjectVitaPanel>();
#endif
			}
			if (!enabled)
			{
				ImGui::EndDisabled();
				if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
					ImGui::SetTooltip("PS Vita tools are only available on Linux.");
			}
			ImGui::EndMenu();
		}

		if (ImGui::BeginMenu("Help"))
		{
			if (ImGui::MenuItem("About"))
				m_PanelManager.OpenPopup<AboutPanel>();

			ImGui::EndMenu();
		}
	}

	void EditorApp::SetEditorScene(Reference<EditorScene> scene)
	{
		m_SelectedEntity = Entity();
		m_EditorScene = scene;
		SceneManager::Get().SetScene(scene);
	}

	void EditorApp::BeginPlay()
	{
		if (!m_EditorScene)
			return;

		if (m_EditorScene->GetEntitiesWith<CameraComponent, TransformComponent>().Empty())
		{
			PX_ERROR("Failed to play Scene, there is no camera.");
			return;
		}

		Reference<Scene> newScene = CreateRef<Scene>();
		m_EditorScene->Copy(newScene);

		const glm::vec2& size = m_ViewportPanel->GetViewportSize();
		newScene->Resize(size.x, size.y);
		
		SceneManager::Get().SetSceneState(SceneState::Playing);
		SceneManager::Get().SetScene(newScene);
		
		m_SelectedEntity = Entity();
	}

	void EditorApp::EndPlay()
	{
		SceneManager::Get().SetSceneState(SceneState::Stopped);
		SceneManager::Get().SetScene(m_EditorScene);
		m_SelectedEntity = Entity();
	}

	void EditorApp::SaveCurrentScene()
	{
		if (!m_EditorScene || !AssetManager::IsValid())
			return;

		Reference<SceneMetadata> metadata = AssetManager::Get()->GetMetadata<SceneMetadata>(m_EditorScene->GetAssetHandle());
		m_EditorScene->Serialize(metadata->GetMetaPath().replace_extension());
	}
}