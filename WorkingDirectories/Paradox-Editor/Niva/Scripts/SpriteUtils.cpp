#include "SpriteUtils.h"

#include <Paradox.h>

using namespace Paradox;

void SpriteUtils::OnCreate()
{
	if (m_Texture == UUID::EMPTY)
		return;

	SpriteComponent& comp = m_Self.GetOrAddComponent<SpriteComponent>();
	comp.texture = m_Texture;
	Reference<Texture2D> textureRef = AssetManager::Get()->GetAsset<Texture2D>(m_Texture);

	if (m_UseTextureAspectRatio)
	{
		float aspectRatio = (float)textureRef->GetWidth() / (float)textureRef->GetHeight();
		TransformComponent& transform = m_Self.GetComponent<TransformComponent>();
		transform.scale.x *= aspectRatio;
	}
}
