#pragma once

#include <Paradox/Scene/Scripts/EntityScript.h>
#include <Paradox/Scene/Scripts/ScriptManager.h>

class Controller : public Paradox::EntityScript
{
public:
	void OnCreate();
	void OnUpdate(float deltaTime);
};

PX_SCRIPT(Controller);