#include "SinBounce.h"

#include <Paradox.h>

using namespace Paradox;

void SinBounce::OnCreate()
{
	TransformComponent& transform = m_Self.GetComponent<TransformComponent>();
	m_StartY = transform.position.y;
	m_Time = transform.position.x * m_Spread / m_Frequency;
}

void SinBounce::OnUpdate(float deltaTime)
{
	PX_PROFILE_FUNCTION();
	TransformComponent& transform = m_Self.GetComponent<TransformComponent>();
	transform.position.y = m_StartY + sin(m_Time * m_Frequency) * m_Amplitude;
	m_Time += deltaTime;
}