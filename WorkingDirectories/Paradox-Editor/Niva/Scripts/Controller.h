#pragma once

#include <Paradox/Scene/Scripts/EntityScript.h>
#include <Paradox/Scene/Scripts/ScriptManager.h>

class Controller : public Paradox::EntityScript
{
public:
	void OnCreate() override;
	void OnUpdate(float deltaTime) override;
};

PX_SCRIPT(Controller);