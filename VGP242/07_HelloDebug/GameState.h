#pragma once

#include <GochuEngine/Inc/GochuEngine.h>

class GameState : public GochuEngine::AppState
{
public:
    void Initialize() override;
    void Terminate() override;
    void Update(float deltaTime) override;
    void Render() override;
    void DebugUI() override;

private:
    void UpdateCamera(float deltaTime);

    GochuEngine::Graphics::Camera mCamera;
};