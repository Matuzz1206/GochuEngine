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
    struct Body
    {
        std::string name;
        GochuEngine::Graphics::MeshBuffer mesh;
        GochuEngine::Graphics::TextureId textureId = 0;

        float radius = 1.0f;       
        float orbitRadius = 0.0f;  
        float orbitSpeed = 0.0f;   
        float spinSpeed = 0.0f;    
        float orbitAngle = 0.0f;
        float spinAngle = 0.0f;
        int parent = -1;           

        GochuEngine::Math::Vector3 position{ 0.0f, 0.0f, 0.0f };
        GochuEngine::Math::Matrix4 world;
    };

    void UpdateCamera(float deltaTime);
    void UpdateBody(Body& body);
    void RenderScene(const GochuEngine::Graphics::Camera& camera);
    void DrawBody(const Body& body, const GochuEngine::Graphics::Camera& camera);
    void AddBody(const char* name, const wchar_t* texture, float radius,
        float orbitRadius, float orbitSpeed, float spinSpeed, int parent = -1);
    bool LoadObj(const std::string& path, GochuEngine::Graphics::MeshPX& outMesh);

    GochuEngine::Graphics::Camera mCamera;
    GochuEngine::Graphics::Camera mFocusCamera;
    GochuEngine::Graphics::RenderTarget mRenderTarget;

    GochuEngine::Graphics::VertexShader mVertexShader;
    GochuEngine::Graphics::PixelShader mPixelShader;
    GochuEngine::Graphics::Sampler mSampler;
    GochuEngine::Graphics::ConstantBuffer mTransformBuffer;

    GochuEngine::Graphics::MeshBuffer mSkyMesh;
    GochuEngine::Graphics::TextureId mSkyTexture = 0;

    std::vector<Body> mBodies;

    Body mObjBody;
    bool mHasObj = false;

    bool mShowRings = true;
    float mSpeedScale = 1.0f;
    int mFocusIndex = 0;   
};