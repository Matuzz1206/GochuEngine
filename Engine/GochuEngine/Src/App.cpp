#include "Precompiled.h"
#include "App.h"
#include "AppState.h"


using namespace GochuEngine;
using namespace GochuEngine::Core;
using namespace GochuEngine::Graphics;
using namespace GochuEngine::Input;

void App::Run(const AppConfig& config)
{
	LOG("App Started");

	// initialize all singletons

	// initialize starting state
	Window myWindow;
	myWindow.Initialize(
		GetModuleHandle(nullptr),
		config.appName,
		config.winWidth,
		config.winHeight
	);
	auto handle = myWindow.GetWindowHandle();
	GraphicsSystem::StaticInitialize(handle, false);
	InputSystem::StaticInitialize(handle);
	DebugUI::StaticInitialize(handle, false, false);
	TextureManager::StaticInitialize("../../Assets/Textures");
	SimpleDraw::StaticInitialize(10000);
	//initialize starting state
	ASSERT(mCurrentState != nullptr, "App: no state is set");
	mCurrentState->Initialize();

	InputSystem* input = InputSystem::Get();
	// updates
	mIsRunning = true;
	while (mIsRunning)
	{
		myWindow.ProcessMessage();
		input->Update();
		// updating all that need updates
		if (!myWindow.IsActive() || input->IsKeyPressed(KeyCode::ESCAPE))
		{

			Quit();
			continue;
		}
		if (mNextState != nullptr)
		{
			mCurrentState->Terminate();
			mCurrentState = std::exchange(mNextState, nullptr);
			mCurrentState->Initialize();
		}
		float deltaTime = TimeUtil::GetDeltaTime();

#if defined(_DEBUG)
		if (deltaTime > 0.5f)
		{
			continue;
		}
#endif
		mCurrentState->Update(deltaTime);

		GraphicsSystem* gs = GraphicsSystem::Get();
		gs->BeginRender();
		mCurrentState->Render();
		DebugUI::BeginRender();
		mCurrentState->DebugUI();
		DebugUI::EndRender();
		gs->EndRender();
	}
	LOG("App is Terminating");
	// terminate last state
	mCurrentState->Terminate();

	// terminate all singletons
	SimpleDraw::StaticTerminate();
	TextureManager::StaticTerminate();
	InputSystem::StaticTerminate();
	DebugUI::StaticTerminate();
	GraphicsSystem::StaticTerminate();

	myWindow.Terminate();
}

void App::Quit()
{
	mIsRunning = false;
}

void App::ChangeState(const std::string& stateName)
{
	auto iter = mAppStates.find(stateName);
	if (iter != mAppStates.end())
	{
		mNextState = iter->second.get();
	}
}