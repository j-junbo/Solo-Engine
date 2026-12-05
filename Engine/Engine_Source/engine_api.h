#pragma once
#include <functional>
#include "registry.h"

struct EngineAPI {
	
	Registry* registry;
	std::function<int(int, int)> square;

};