#include "pxpch.h"
#include "Application.h"

#include "Paradox/Core/Log.h"
#include "Paradox/Core/Time.h"
#include "Paradox/Renderer/Renderer.h"
#include "Paradox/Scene/Scripts/ScriptManager.h"
#include "Paradox/Scene/SceneManager.h"

namespace Paradox {

	Application* Application::s_Instance = nullptr;

	Application::Application(const WindowCreateProperties& windowProps, const CommandLineParser& args)
		: m_CommandLineArgs(args)
	{
		PX_CORE_ASSERT(!s_Instance, "Application instance already exists.");
		PX_CORE_INFO("Paradox Engine {0} ({1}, {2})", PX_VERSION, PX_PLATFORM_NAME, PX_BUILD_CONFIG_NAME);
		PX_CORE_INFO("Starting Application");
		s_Instance = this;

		Log::Get().SetEventCallback(PX_BIND_FN(Application::BroadcastEvent));

		const std::string& graphicsAPI = m_CommandLineArgs.GetOrDefault<std::string>("renderer", GraphicsContext::GraphicsAPIToString(windowProps.graphicsAPI));
		GraphicsContext::SetGraphicsAPI(GraphicsContext::StringToGraphicsAPI(graphicsAPI));

		m_Window = Window::Create(windowProps);
		m_Window->Init();
		m_Window->SetEventCallback(PX_BIND_FN(Application::BroadcastEvent));

		Renderer::Init();
		ScriptManager::Init();
		SceneManager::Init();

		m_ImGuiRenderer = ImGuiRenderer::Create();
		if (m_ImGuiRenderer)
			m_ImGuiRenderer->Init();
	}

	void Application::Run()
	{
		while (m_Running)
		{
			PX_PROFILE_SCOPE("RunLoop")
			float time = Time::GetTime();
			float deltaTime = time - m_LastFrameTime;
			m_LastFrameTime = time;

			if (!m_Minimized)
			{
				Renderer::BeginFrame();

				{
					PX_PROFILE_SCOPE("App OnUpdate");
					OnUpdate(deltaTime);
				}

				if (m_ImGuiRenderer)
				{
					m_ImGuiRenderer->BeginFrame();
					{
						PX_PROFILE_SCOPE("App OnImGuiRender");
						OnImGuiRender(deltaTime);
					}
					m_ImGuiRenderer->EndFrame();
				}

				Renderer::EndFrame();

				SceneManager::Get().Update();
			}

			m_Window->OnUpdate();
			PX_PROFILE_FRAME_MARK();
		}

		OnShutdown();

		if (m_ImGuiRenderer)
			m_ImGuiRenderer->Shutdown();
		m_Window->GetGraphicsContext()->WaitIdle();
		SceneManager::Shutdown();
		ScriptManager::Shutdown();
		Renderer::Shutdown();
	}

	void Application::Stop()
	{
		PX_CORE_INFO("Stopping Application");
		Log::Get().ClearEventCallback();
		m_Running = false;
	}

	void Application::BroadcastEvent(Event& event)
	{
		OnEvent(event);

		EventDispatcher dispatcher(event);
		dispatcher.Dispatch<WindowIconifyEvent>(PX_BIND_FN(Application::OnWindowIconified));
		dispatcher.Dispatch<WindowResizeEvent>(PX_BIND_FN(Application::OnWindowResized));
		dispatcher.Dispatch<WindowCloseEvent>(PX_BIND_FN(Application::OnWindowClosed));
	}

	bool Application::OnWindowResized(WindowResizeEvent& e)
	{
		if (e.GetWidth() == 0 || e.GetHeight() == 0)
		{
			m_Minimized = true;
			return false;
		}

		m_Minimized = false;
		m_Window->GetSwapChain()->RequestResize();
		return false;
	}

	bool Application::OnWindowClosed(WindowCloseEvent& e)
	{
		Stop();
		return true;
	}

	bool Application::OnWindowIconified(WindowIconifyEvent& e)
	{
		m_Minimized = e.IsMinimized();
		return false;
	}
}
