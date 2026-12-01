#pragma once

#include <Paradox/Scene/Scripts/EntityScript.h>
#include <Paradox/Scene/Scripts/ScriptManager.h>

class Test : public Paradox::EntityScript
{
public:
	void OnCreate();
};

PX_SCRIPT(Test);