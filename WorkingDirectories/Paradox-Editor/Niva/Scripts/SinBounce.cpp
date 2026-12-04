#include "SinBounce.h"

#include <Paradox.h>

using namespace Paradox;

void SinBounce::OnCreate()
{
	TransformComponent& transform = m_Self.GetComponent<TransformComponent>();
	transform.position.y = 1.f;
}

void SinBounce::OnUpdate(float deltaTime)
{
	PX_PROFILE_FUNCTION();
	TransformComponent& transform = m_Self.GetComponent<TransformComponent>();
	transform.position.y += sin(m_Time * 2.f) * 0.005f;
	m_Time += deltaTime;
}