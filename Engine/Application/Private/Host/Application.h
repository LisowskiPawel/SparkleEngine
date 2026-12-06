#pragma once

#include "ApplicationAPI.h"

class SPARKLE_APPLICATION_API Application
{
public:
	virtual ~Application();

	Application(const Application&) = delete;
	Application& operator=(const Application&) = delete;
	Application(Application&&) = delete;
	Application& operator=(Application&&) = delete;

	int Launch(const char* failureTitle);

protected:
	Application();

private:
	virtual void Initialize() = 0;
	virtual bool Tick() = 0;
	virtual void Shutdown() = 0;

	void Run();
};
