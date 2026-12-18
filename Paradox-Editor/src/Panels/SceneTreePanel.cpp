#include "SceneTreePanel.h"

#include "EditorApp.h"

#include <imgui.h>

namespace Paradox
{
	SceneTreePanel::SceneTreePanel()
		: Panel("Scene Tree"), m_AppRef((EditorApp&)Application::Get()) {}

	void SceneTreePanel::OnImGuiRender(bool* opened, float deltaTime)
	{
		PX_PROFILE_FUNCTION();

		if (!ImGui::Begin("Scene Tree", opened))
		{
			ImGui::End();
			return;
		}

		m_WindowHovered = ImGui::IsWindowHovered(ImGuiHoveredFlags_ChildWindows);

		m_Scene = SceneManager::Get().GetActiveScene();
		if (!m_Scene)
		{
			ImGui::Text("No Scene");
			ImGui::End();
			return;
		}

		for (auto entity : m_Scene->GetEntitiesWith<IDComponent>())
		{
			DrawEntry(entity);
		}

		if (ImGui::BeginPopupContextWindow("SceneTreeContextMenu", ImGuiPopupFlags_NoOpenOverItems))
		{
			if (ImGui::MenuItem("Create Empty Entity"))
				m_Scene->CreateEntity("Empty Entity");

			ImGui::EndPopup();
		}

		ImGui::End();
	}

	void SceneTreePanel::OnEvent(Event& event)
	{
		EventDispatcher dispatcher = EventDispatcher(event);
		dispatcher.Dispatch<KeyPressEvent>(PX_BIND_FN(SceneTreePanel::OnKeyPress));
	}

	void SceneTreePanel::DrawEntry(Entity& entity)
	{
		ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_SpanAvailWidth | ImGuiTreeNodeFlags_Leaf;
		bool opened = ImGui::TreeNodeEx((void*)(uint64_t)(uint32_t)entity, flags, "%s", entity.GetComponent<NameComponent>().name.c_str());

		if (ImGui::IsItemClicked())
			m_AppRef.SetSelectedEntity(entity);

		bool entityDestroyed = false;
		if (ImGui::BeginPopupContextItem())
		{
			if (ImGui::MenuItem("Copy ID"))
				ImGui::SetClipboardText(entity.GetUUID().ToString().c_str());
			if (ImGui::MenuItem("Duplicate"))
				m_Scene->DuplicateEntity(entity);
			if (ImGui::MenuItem("Delete", "Delete"))
				entityDestroyed = true;

			ImGui::EndPopup();
		}
		
		if (opened)
			ImGui::TreePop();

		if (entityDestroyed)
			m_Scene->DestroyEntity(entity);
	}

	bool SceneTreePanel::OnKeyPress(KeyPressEvent& event)
	{
		// Destroy selected entity
		if (event.GetKeyCode() == Keyboard::Delete && m_WindowHovered && m_AppRef.GetSelectedEntity().IsValid())
		{
			m_Scene->DestroyEntity(m_AppRef.GetSelectedEntity());
			m_AppRef.SetSelectedEntity(Entity());
			return true;
		}

		return false;
	}
}