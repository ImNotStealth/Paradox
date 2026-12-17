#include "Boid.h"

#include "BoidManager.h"

#include <Paradox.h>
#define _USE_MATH_DEFINES
#include <math.h>

#define MAX_WIDTH 100.f
#define MAX_HEIGHT 50.f


void Boid::OnCreate()
{
    TransformComponent& transform = m_Self.GetComponent<TransformComponent>();
    transform.position.x = (std::rand() / (float)RAND_MAX) * MAX_WIDTH;
    transform.position.y = (std::rand() / (float)RAND_MAX) * MAX_HEIGHT;

    SpriteComponent& sprite = m_Self.GetOrAddComponent<SpriteComponent>();
    sprite.texture = UUID("33feeacb0b584e7eb8982590c667562c");
    switch (rand() % 5)
    {
    case 0:
        sprite.color = glm::vec4(100.f / 255, 200.f / 255, 255.f / 255, 255.f / 255);
        break;
    case 1:
        sprite.color = glm::vec4(255.f / 255, 150.f / 255, 100.f / 255, 255.f / 255);
        break;
    case 2:
        sprite.color = glm::vec4(150.f / 255, 255.f / 255, 150.f / 255, 255.f / 255);
        break;
    case 3:
        sprite.color = glm::vec4(255.f / 255, 200.f / 255, 150.f / 255, 255.f / 255);
        break;
    case 4:
        sprite.color = glm::vec4(200.f / 255, 150.f / 255, 255.f / 255, 255.f / 255);
        break;
    }

    float randomAngle = (rand() / (float)RAND_MAX) * 2.f * M_PI;
    m_Velocity = glm::vec2(std::cos(randomAngle), std::sin(randomAngle)) * BoidManager::Get().m_MaxSpeed;
}

void Boid::OnUpdate(float deltaTime)
{
    PX_PROFILE_FUNCTION();
    Flock();

    m_Velocity += m_Acceleration * deltaTime;

    const float speed = glm::length(m_Velocity);
    if (speed > BoidManager::Get().m_MaxSpeed)
        m_Velocity = glm::normalize(m_Velocity) * BoidManager::Get().m_MaxSpeed;

    TransformComponent& transform = m_Self.GetComponent<TransformComponent>();
    glm::vec3& position = transform.position;
    position += glm::vec3(m_Velocity.x, m_Velocity.y, 0.f) * deltaTime;

    if (position.x < 0)       position.x += MAX_WIDTH;
    if (position.x >= MAX_WIDTH)  position.x -= MAX_WIDTH;
    if (position.y < 0)       position.y += MAX_HEIGHT;
    if (position.y >= MAX_HEIGHT)  position.y -= MAX_HEIGHT;
}

void Boid::Flock()
{
    PX_PROFILE_FUNCTION();
    BoidManager& m = BoidManager::Get();
    const std::vector<Entity>& entities = m.GetBoids();
    const glm::vec3 selfPos = m_Self.GetComponent<TransformComponent>().position;

    const float rSep = m.m_RadiusSeparation, rAli = m.m_RadiusAlignment, rCoh = m.m_RadiusCohesion;
    const float maxR2 = std::max({ rSep, rAli, rCoh }) * std::max({ rSep, rAli, rCoh });

    glm::vec2 sep(0.f), ali(0.f), coh(0.f);
    int sepN = 0, aliN = 0, cohN = 0;

    for (Entity other : entities)
    {
        const glm::vec2 diff = glm::vec2(selfPos - other.GetComponent<TransformComponent>().position); // self - other
        const float d2 = glm::dot(diff, diff);
        if (d2 == 0.f || d2 >= maxR2)
            continue;                       // cheap early-out, no sqrt

        const float d = std::sqrt(d2);

        if (d < rSep)
        {
            sep += (diff / d) * (rSep - d);  // same as normalize(diff) * rSep * coeff
            ++sepN;
        }
        if (d < rAli)
        {
            if (Boid* ob = other.GetComponent<ScriptComponent>().GetScript<Boid>("Boid"))
            {
                ali += ((rAli - d) / rAli) * glm::normalize(ob->m_Velocity);
                ++aliN;
            }
        }
        if (d < rCoh)
        {
            coh += ((rCoh - d) / rCoh) * -diff;   // other - self
            ++cohN;
        }
    }

    if (sepN) sep /= (float)sepN;
    if (aliN) ali /= (float)aliN;
    if (cohN) coh /= (float)cohN;

    m_Acceleration = m.m_WeightTotal * (m.m_WeightSeparation * sep + m.m_WeightAlignment * ali + m.m_WeightCohesion * coh);

    const float maxAccel = m.m_MaxSpeed * 20.f;
    if (glm::length(m_Acceleration) > maxAccel)
        m_Acceleration = glm::normalize(m_Acceleration) * maxAccel;
}