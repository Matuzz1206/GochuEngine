#include "GameState.h"
#include <fstream>
#include <sstream>

using namespace GochuEngine;
using namespace GochuEngine::Graphics;
using namespace GochuEngine::Input;
using namespace GochuEngine::Math;

namespace
{
    constexpr int kEarth = 3;
    constexpr int kFirstPlanet = 1;   
    constexpr int kLastPlanet = 9;    

    constexpr const wchar_t* kSkyTex = L"space.jpg";
    constexpr const wchar_t* kSunTex = L"sun.jpg";
    constexpr const wchar_t* kMercuryTex = L"mercury.jpg";
    constexpr const wchar_t* kVenusTex = L"venus.jpg";
    constexpr const wchar_t* kEarthTex = L"earth.jpg";
    constexpr const wchar_t* kMarsTex = L"mars.jpg";
    constexpr const wchar_t* kJupiterTex = L"jupiter.jpg";
    constexpr const wchar_t* kSaturnTex = L"saturn.jpg";
    constexpr const wchar_t* kUranusTex = L"uranus.jpg";
    constexpr const wchar_t* kNeptuneTex = L"neptune.jpg";
    constexpr const wchar_t* kPlutoTex = L"pluto.jpg";
    constexpr const wchar_t* kObjTex = L"pluto.jpg";   
    constexpr const char* kObjPath = "../../Textures/Asteroid.obj";

    const char* kFocusNames[] =
    {
        "None", "Sun", "Mercury", "Venus", "Earth", "Mars", "Jupiter",
        "Saturn", "Uranus", "Neptune", "Pluto", "Moon"
    };
}

void GameState::AddBody(const char* name, const wchar_t* texture, float radius,
    float orbitRadius, float orbitSpeed, float spinSpeed, int parent)
{
    Body body;
    body.name = name;
    body.radius = radius;
    body.orbitRadius = orbitRadius;
    body.orbitSpeed = orbitSpeed;
    body.spinSpeed = spinSpeed;
    body.parent = parent;
    body.mesh.Initialize(MeshBuilder::CreateSpherePX(40, 40, 1.0f));   
    body.textureId = TextureManager::Get()->LoadTexture(texture);
    mBodies.push_back(std::move(body));
}

void GameState::Initialize()
{
    mCamera.SetPosition({ 0.0f, 40.0f, -100.0f });
    mCamera.SetLookAt({ 0.0f, 0.0f, 0.0f });

    mFocusCamera.SetAspectRatio(1.0f);

    std::filesystem::path shaderFile = L"../../Assets/Shaders/DoTexture.fx";
    mVertexShader.Initialize<VertexPX>(shaderFile);
    mPixelShader.Initialize(shaderFile);
    mSampler.Initialize(Sampler::Filter::Linear, Sampler::AddressMode::Wrap);
    mTransformBuffer.Initialize(sizeof(Matrix4));

    mSkyMesh.Initialize(MeshBuilder::CreateSkySpherePX(30, 30, 500.0f));
    mSkyTexture = TextureManager::Get()->LoadTexture(kSkyTex);

    mRenderTarget.Initialize(512, 512, RenderTarget::Format::RGBA_U8);

    mBodies.reserve(11);
    AddBody("Sun", kSunTex, 6.0f, 0.0f, 0.0f, 0.2f);
    AddBody("Mercury", kMercuryTex, 0.8f, 10.0f, 4.15f, 0.5f);
    AddBody("Venus", kVenusTex, 1.2f, 14.0f, 1.62f, -0.3f);
    AddBody("Earth", kEarthTex, 1.3f, 19.0f, 1.00f, 2.0f);
    AddBody("Mars", kMarsTex, 1.0f, 24.0f, 0.53f, 1.9f);
    AddBody("Jupiter", kJupiterTex, 3.5f, 32.0f, 0.084f, 4.0f);
    AddBody("Saturn", kSaturnTex, 3.0f, 42.0f, 0.034f, 3.8f);
    AddBody("Uranus", kUranusTex, 2.0f, 50.0f, 0.012f, 2.5f);
    AddBody("Neptune", kNeptuneTex, 2.0f, 57.0f, 0.006f, 2.4f);
    AddBody("Pluto", kPlutoTex, 0.5f, 63.0f, 0.004f, 0.4f);
    AddBody("Moon", kPlutoTex, 0.4f, 2.5f, 5.0f, 1.0f, kEarth);   

    MeshPX objMesh;
    if (LoadObj(kObjPath, objMesh))
    {
        mObjBody.name = "Obj";
        mObjBody.mesh.Initialize(objMesh);
        mObjBody.textureId = TextureManager::Get()->LoadTexture(kObjTex);
        mObjBody.radius = 2.0f;
        mObjBody.orbitRadius = 72.0f;
        mObjBody.orbitSpeed = 0.05f;
        mObjBody.spinSpeed = 0.5f;
        mHasObj = true;
    }
}
void GameState::Terminate()
{
    if (mHasObj)
    {
        mObjBody.mesh.Terminate();
        mHasObj = false;
    }
    for (auto& b : mBodies)
        b.mesh.Terminate();
    mBodies.clear();

    mSkyMesh.Terminate();
    mRenderTarget.Terminate();
    mTransformBuffer.Terminate();
    mSampler.Terminate();
    mPixelShader.Terminate();
    mVertexShader.Terminate();
}

void GameState::UpdateBody(Body& body)
{
    float px = 0.0f, py = 0.0f, pz = 0.0f;
    if (body.parent >= 0)
    {
        const Vector3& p = mBodies[body.parent].position;
        px = p.x; py = p.y; pz = p.z;
    }

    body.position = Vector3
    {
        px + cosf(body.orbitAngle) * body.orbitRadius,
        py,
        pz + sinf(body.orbitAngle) * body.orbitRadius
    };

    body.world =
        Matrix4::Scaling(body.radius) *
        Matrix4::RotationY(body.spinAngle) *
        Matrix4::Translation(body.position);
}

void GameState::Update(float deltaTime)
{
    UpdateCamera(deltaTime);

    const float dt = deltaTime * mSpeedScale;
    for (auto& body : mBodies)   
    {
        body.orbitAngle += body.orbitSpeed * dt;
        body.spinAngle += body.spinSpeed * dt;
        UpdateBody(body);
    }

    if (mHasObj)
    {
        mObjBody.orbitAngle += mObjBody.orbitSpeed * dt;
        mObjBody.spinAngle += mObjBody.spinSpeed * dt;
        UpdateBody(mObjBody);
    }
    if (mFocusIndex > 0 && mFocusIndex <= (int)mBodies.size())
    {
        const Body& target = mBodies[mFocusIndex - 1];
        const float dist = target.radius * 4.0f + 2.0f;
        mFocusCamera.SetPosition({ target.position.x,
                                   target.position.y + target.radius,
                                   target.position.z - dist });
        mFocusCamera.SetLookAt(target.position);
    }
}
void GameState::DrawBody(const Body& body, const Camera& camera)
{
    Matrix4 wvp = body.world * camera.GetViewMatrix() * camera.GetProjectionMatrix();
    wvp = Transpose(wvp);                  
    mTransformBuffer.Update(&wvp);         
    TextureManager::Get()->BindPS(body.textureId, 0);
    body.mesh.Render();
}

void GameState::RenderScene(const Camera& camera)
{
    mVertexShader.Bind();
    mPixelShader.Bind();
    mSampler.BindPS(0);
    mTransformBuffer.BindVS(0);

    Matrix4 skyWvp = Matrix4::Translation(camera.GetPosition())
        * camera.GetViewMatrix() * camera.GetProjectionMatrix();
    skyWvp = Transpose(skyWvp);
    mTransformBuffer.Update(&skyWvp);
    TextureManager::Get()->BindPS(mSkyTexture, 0);
    mSkyMesh.Render();

    for (const auto& body : mBodies)
        DrawBody(body, camera);
    if (mHasObj)
        DrawBody(mObjBody, camera);

    if (mShowRings)
    {
        for (int i = kFirstPlanet; i <= kLastPlanet; ++i)
            SimpleDraw::AddGroundCircle(100, mBodies[i].orbitRadius, Colors::Gray);
    }
    SimpleDraw::Render(camera);
}

void GameState::Render()
{
    if (mFocusIndex > 0)
    {
        mRenderTarget.BeginRender();
        RenderScene(mFocusCamera);
        mRenderTarget.EndRender();
    }

    RenderScene(mCamera);
}

void GameState::DebugUI()
{
    ImGui::Begin("Solar System", nullptr, ImGuiWindowFlags_AlwaysAutoResize);

    ImGui::Checkbox("Show Orbit Rings", &mShowRings);
    ImGui::DragFloat("Speed", &mSpeedScale, 0.05f, 0.0f, 20.0f);

    if (ImGui::CollapsingHeader("Per-Body Speeds"))
    {
        for (auto& body : mBodies)
        {
            ImGui::PushID(body.name.c_str());
            ImGui::Text("%s", body.name.c_str());
            ImGui::DragFloat("Year", &body.orbitSpeed, 0.01f);
            ImGui::DragFloat("Day", &body.spinSpeed, 0.01f);
            ImGui::PopID();
        }
    }

    ImGui::Combo("Focus", &mFocusIndex, kFocusNames, (int)std::size(kFocusNames));
    if (mFocusIndex > 0)
    {
        ImGui::Image(reinterpret_cast<ImTextureID>(mRenderTarget.GetRawData()), { 256, 256 });
    }

    ImGui::End();
}

void GameState::UpdateCamera(float deltaTime)
{
    InputSystem* input = InputSystem::Get();
    const float moveSpeed = input->IsKeyDown(KeyCode::LSHIFT) ? 40.0f : 10.0f;
    const float turnSpeed = 1.0f;

    if (input->IsKeyDown(KeyCode::W)) mCamera.Walk(moveSpeed * deltaTime);
    else if (input->IsKeyDown(KeyCode::S)) mCamera.Walk(-moveSpeed * deltaTime);
    if (input->IsKeyDown(KeyCode::D)) mCamera.Strafe(moveSpeed * deltaTime);
    else if (input->IsKeyDown(KeyCode::A)) mCamera.Strafe(-moveSpeed * deltaTime);
    if (input->IsKeyDown(KeyCode::Q)) mCamera.Rise(moveSpeed * deltaTime);
    else if (input->IsKeyDown(KeyCode::E)) mCamera.Rise(-moveSpeed * deltaTime);

    if (input->IsMouseDown(MouseButton::RBUTTON))
    {
        mCamera.Yaw(input->GetMouseMoveX() * turnSpeed * deltaTime);
        mCamera.Pitch(input->GetMouseMoveY() * turnSpeed * deltaTime);
    }
}

bool GameState::LoadObj(const std::string& path, MeshPX& outMesh)
{
    std::ifstream file(path);
    if (!file.is_open())
        return false;

    std::vector<Vector3> positions;
    std::vector<Vector2> uvs;
    std::string line;

    while (std::getline(file, line))
    {
        std::istringstream ss(line);
        std::string tag;
        ss >> tag;

        if (tag == "v")
        {
            float x = 0.0f, y = 0.0f, z = 0.0f;
            ss >> x >> y >> z;
            positions.push_back({ x, y, z });
        }
        else if (tag == "vt")
        {
            float u = 0.0f, v = 0.0f;
            ss >> u >> v;
            uvs.push_back({ u, 1.0f - v });   
        }
        else if (tag == "f")
        {
            std::vector<uint32_t> face;
            std::string token;
            while (ss >> token)
            {
                int vi = 0, ti = 0;
                sscanf_s(token.c_str(), "%d/%d", &vi, &ti);   
                if (vi < 1 || vi >(int)positions.size())
                    continue;

                VertexPX vert;
                vert.position = positions[vi - 1];
                if (ti >= 1 && ti <= (int)uvs.size())
                    vert.uvCoord = uvs[ti - 1];
                else
                    vert.uvCoord = { 0.0f, 0.0f };

                outMesh.vertices.push_back(vert);
                face.push_back((uint32_t)outMesh.vertices.size() - 1);
            }

            for (size_t i = 1; i + 1 < face.size(); ++i)   
            {
                outMesh.indices.push_back(face[0]);
                outMesh.indices.push_back(face[i]);
                outMesh.indices.push_back(face[i + 1]);
            }
        }
    }
    return !outMesh.vertices.empty();
} 