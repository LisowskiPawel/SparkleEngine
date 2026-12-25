// The inspector: lets the user view and edit the properties of the selected scene object.

#pragma once

class EditorSceneSession;

void DrawSceneInspector(EditorSceneSession& scene, float topInsetPixels, float& widthPixels, bool bDisableInteraction);
