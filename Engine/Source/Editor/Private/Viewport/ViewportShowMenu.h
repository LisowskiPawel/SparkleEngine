// Lets the user switch individual kinds of scene content and lighting on or off in the rendered image.

#pragma once

#include "Core/Public/Console/CVarControl.h"

#include <string>

void DrawViewportShowMenu(const CVarControlExecutor& executor, bool bDisableInteraction, std::string& error);
