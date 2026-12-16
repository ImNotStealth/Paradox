#pragma once

#include <Paradox/Scene/Scripts/EntityScript.h>
#include <Paradox/Scene/Scripts/ScriptManager.h>

class SpriteUtils : public Paradox::EntityScript
{
public:
	PX_BODY(SpriteUtils);

	void OnCreate() override;

private:
	PX_PROPERTY(bool, m_UseTextureAspectRatio, true);
	PX_PROPERTY(Paradox::UUID, m_Texture, Paradox::UUID::EMPTY);
};