///////////////////////////////////////////////////////////////////////////////
// CharacterScene.cpp - Character selection scene implementation
///////////////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "CharacterScene.h"
#include "SceneCore.h"
#include "Character/CharacterManager.h"
#include "World/MapInfra/MapManager.h"
#include "Render/Textures/ZzzOpenglUtil.h"
#include "Render/Core/RenderConfig.h"
#include "Engine/Object/ZzzObject.h"
#include "Engine/Object/ZzzCharacter.h"
#include "Render/Terrain/ZzzLodTerrain.h"
#include "Engine/Object/ZzzInterface.h"
#include "Input/Selection.h"
#include "Engine/Object/ZzzInfomation.h"
#include "Render/Effects/ZzzEffect.h"
#include "Engine/AI/GOBoid.h"
#include "GameLogic/Pets/w_PetProcess.h"
#include "UI/Legacy/UIMng.h"
#include "Core/Input/Input.h"
#include "Network/Server/WSclient.h"
#include "Network/Server/CSMapServer.h"
#include "Core/Utilities/Log/muConsoleDebug.h"
#include "UI/NewUI/NewUISystem.h"
#include "Audio/DSPlaySound.h"
#include "App/Platform/Windows/Winmain.h"
#include "SceneCommon.h"
#include "Camera/CameraUtility.h"
#include "Camera/CameraManager.h"
#include "Engine/Object/ZzzOpenData.h"
#include "LoginScene.h"
#include "Camera/CameraProjection.h"
#ifdef _EDITOR
#include "Camera/CameraMode.h"
#include "Camera/FrustumRenderer.h"
#endif

#include <filesystem>
#include <cmath>
#include "ClassicSelection.h"

namespace ClassicSelection
{
    static bool active = false;

    void Release()
    {
        if (!active) return;
        for (int id = ForestLeft; id < End; ++id) DeleteBitmap(id);
        active = false;
    }

    static void Load()
    {
        Release();
        constexpr const wchar_t* files[] = {
            L"Back1.ozj",
            L"Back2.ozj",
            L"back3.OZJ",
            L"back4.OZJ",
            L"bkmoon.OZJ",
            L"cloud.OZJ",
            L"main_earth.OZJ",
            L"grass2.OZT",
            L"Interface01.ozt",
            L"Interface02.ozt",
            L"Interface03.ozt",
            L"Interface04.ozt",
            L"New_Character201.OZT",
            L"New_Character202.OZJ",
            L"Ok01.OZT",
            L"Ok02.OZJ",
            L"Delete01.OZT",
            L"Delete02.OZJ",
        };
        static_assert(sizeof(files) / sizeof(*files) == End - ForestLeft);
        const std::filesystem::path folder(L"Data/ClassicSelection");
        std::error_code ec;
        for (const auto* file : files)
            if (!std::filesystem::is_regular_file(folder / file, ec)) return;

        int id = ForestLeft;
        for (const auto* file : files)
        {
            auto path = std::filesystem::path(L"ClassicSelection") / file;
            path.replace_extension(id >= Grass && id != NewGlow && id != OkGlow && id != DeleteGlow ? L".tga" : L".jpg");
            if (!LoadBitmap(path.wstring().c_str(), id, GL_LINEAR, GL_CLAMP_TO_EDGE))
            {
                while (id > ForestLeft) DeleteBitmap(--id);
                return;
            }
            ++id;
        }
        active = true;
    }

    bool Enabled() { return active; }

    static void DrawGrass(int first, int last)
    {
        EnableAlphaTest();
        constexpr int columns = 26;
        for (int row = first; row < last; ++row)
        {
            const float shade = 0.52f + 0.035f * row;
            glColor3f(shade, shade, shade);
            for (int col = -2; col < columns; ++col)
            {
                const unsigned seed = (row * 71 + (col + 2) * 139) * 2654435761u;
                const float x = col * (640.f / columns) + (seed % 19);
                const float y = 274.f + row * 22.f + ((seed >> 8) % 21) + 0.055f * x;
                const float size = 61.f + 3.f * row + ((seed >> 16) % 18);
                const bool flip = (seed & 1024) != 0;
                RenderBitmap(Grass, x, y, size, size, flip ? 1.f : 0.f, 0.f, flip ? -1.f : 1.f, 1.f);
            }
        }
        glColor3f(1.f, 1.f, 1.f);
    }

    static void DrawBackdrop()
    {
        BeginBitmap();
        DisableAlphaBlend();
        glColor3f(1.f, 1.f, 1.f);
        RenderBitmap(ForestLeft, 0, 0, 320, 320);
        RenderBitmap(ForestRight, 320, 0, 320, 320);
        RenderBitmap(FloorLeft, 0, 320, 320, 80);
        RenderBitmap(FloorRight, 320, 320, 320, 80);
        EnableAlphaBlend();
        RenderBitmap(Moon, 291, 86, 56, 45, 0, 0, 45.f / 64, 36.f / 64);
        const float drift = 15.f * std::sin(float(WorldTime * 0.00025));
        RenderBitmap(Mist, 120 + drift, 180, 400, 154, 0, 0, 1, 123.f / 128);
        DisableAlphaBlend();
        glColor3f(0.58f, 0.58f, 0.58f);
        RenderBitmap(Earth, 0, 338, 640, 160);
        DrawGrass(0, 5);
        EndBitmap();
        DisableAlphaBlend();
        EnableDepthTest();
        EnableDepthMask();
    }
}

// External declarations
extern EGameScene SceneFlag;
extern int ErrorMessage;
extern CHARACTER CharacterView;
extern int SelectedCharacter;
extern int g_iKeyPadEnable;
extern int g_iChatInputType;
extern CUITextInputBox* g_pSinglePasswdInputBox;
extern BOOL g_bIMEBlock;
extern DWORD g_dwBKConv;
extern DWORD g_dwBKSent;
extern HWND g_hWnd;
extern CErrorReport g_ErrorReport;
extern double WorldTime;
extern int MouseX;
extern int MouseY;
extern vec3_t MouseTarget;

// Forward declaration
BOOL Util_CheckOption(std::wstring lpszCommandLine, wchar_t cOption, std::wstring& lpszString);

void StartGame()
{
    {
        if (SelectedHero < 0 || SelectedHero >= MAX_CHARACTERS_PER_ACCOUNT)
        {
            return;
        }

        if (CTLCODE_01BLOCKCHAR & CharactersClient[SelectedHero].CtlCode)
            CUIMng::Instance().PopUpMsgWin(MESSAGE_BLOCKED_CHARACTER);
        else
        {
            CharacterAttribute->Level = CharactersClient[SelectedHero].Level;
            CharacterAttribute->Class = CharactersClient[SelectedHero].Class;
            CharacterAttribute->Skin = CharactersClient[SelectedHero].Skin;
            ::wcscpy_s(CharacterAttribute->Name, MAX_USERNAME_SIZE + 1, CharactersClient[SelectedHero].ID);

            ::ReleaseCharacterSceneData();
            InitLoading = false;
            SceneFlag = LOADING_SCENE;
        }
    }
}

void CreateCharacterScene()
{
    g_pNewUIMng->ResetActiveUIObj();

    EnableMainRender = true;
    MouseOnWindow = false;
    ErrorMessage = 0;

    gMapManager.WorldActive = WD_74NEW_CHARACTER_SCENE;

    gMapManager.LoadWorld(gMapManager.WorldActive);
    OpenCharacterSceneData();
    ClassicSelection::Load();

    CreateCharacterPointer(&CharacterView, MODEL_FACE + 1, 0, 0);
    CharacterView.Class = CLASS_KNIGHT;
    CharacterView.SkinIndex = gCharacterManager.GetSkinModelIndex(CLASS_KNIGHT);
    CharacterView.Object.Kind = 0;

    SelectedHero = -1;
    CUIMng::Instance().CreateCharacterScene();

    ClearInventory();
    CharacterAttribute->SkillNumber = 0;

    for (int i = 0; i < MAX_MAGIC; i++)
        CharacterAttribute->Skill[i] = AT_SKILL_UNDEFINED;

    for (int i = EQUIPMENT_WEAPON_RIGHT; i < EQUIPMENT_HELPER; i++)
        CharacterMachine->Equipment[i].Level = 0;

    g_pNewUISystem->HideAll();

    g_iKeyPadEnable = 0;
    GuildInputEnable = false;
    TabInputEnable = false;
    GoldInputEnable = false;
    InputEnable = true;
    ClearInput();
    InputIndex = 0;
    InputTextWidth = 90;
    InputNumber = 1;

    for (int i = 0; i < MAX_WHISPER; i++)
    {
        g_pChatListBox->AddText(L"", L"", SEASON3B::TYPE_WHISPER_MESSAGE);
    }

    HIMC hIMC = ImmGetContext(g_hWnd);
    DWORD Conversion, Sentence;

    Conversion = IME_CMODE_NATIVE;
    Sentence = IME_SMODE_NONE;

    g_bIMEBlock = FALSE;
    RestoreIMEStatus();
    ImmSetConversionStatus(hIMC, Conversion, Sentence);
    ImmGetConversionStatus(hIMC, &g_dwBKConv, &g_dwBKSent);
    SaveIMEStatus();
    ImmReleaseContext(g_hWnd, hIMC);
    g_bIMEBlock = TRUE;

    g_ErrorReport.Write(L"> Character scene init success.\r\n");
}

void NewMoveCharacterScene()
{
    if (CurrentProtocolState < RECEIVE_CHARACTERS_LIST)
    {
        return;
    }

    if (!InitCharacterScene)
    {
        InitCharacterScene = true;
        CreateCharacterScene();
    }
    InitTerrainLight();
    MoveObjects();
    MoveMounts();

    // Update camera BEFORE checking character visibility
    MoveCamera();

    // Now check character visibility with updated frustum
    MoveCharactersClient();
    MoveCharacterClient(&CharacterView);

    MoveEffects();
    MoveJoints();
    MoveParticles();
    MoveBoids();

    ThePetProcess().UpdatePets();

#if defined _DEBUG || defined FOR_WORK
    std::wstring lpszTemp = { 0 };
    if (::Util_CheckOption(::GetCommandLine(), L'c', lpszTemp))
    {
        SelectedHero = ::_wtoi(lpszTemp.c_str());
        ::StartGame();
    }
#endif

    CInput& rInput = CInput::Instance();
    CUIMng& rUIMng = CUIMng::Instance();

    if (rInput.IsKeyDown(VK_RETURN))
    {
        if (!(rUIMng.m_MsgWin.IsShow() || rUIMng.m_CharMakeWin.IsShow()
            || rUIMng.m_SysMenuWin.IsShow() || rUIMng.m_OptionWin.IsShow())
            && SelectedHero > -1 && SelectedHero < MAX_CHARACTERS_PER_ACCOUNT)
        {
            ::PlayBuffer(SOUND_CLICK01);

            if (SelectedCharacter >= 0)
                SelectedHero = SelectedCharacter;

            ::StartGame();
        }
    }
    // ESC menu toggle is handled by CUIMng::Update()

    if (rUIMng.IsCursorOnUI())
    {
        return;
    }

    if (rInput.IsLBtnDbl() && rUIMng.m_CharSelMainWin.IsShow())
    {
        if (SelectedCharacter < 0 || SelectedCharacter >= MAX_CHARACTERS_PER_ACCOUNT)
        {
            return;
        }

        SelectedHero = SelectedCharacter;
        ::StartGame();
    }
    else if (rInput.IsLBtnDn())
    {
        if (SelectedCharacter < 0 || SelectedCharacter >= MAX_CHARACTERS_PER_ACCOUNT)
            SelectedHero = -1;
        else
            SelectedHero = SelectedCharacter;
        rUIMng.m_CharSelMainWin.UpdateDisplay();
    }

    g_ConsoleDebug->UpdateMainScene();
}

/**
 * @brief Sets up viewport and character positioning for character selection scene.
 *
 * @param outWidth Output screen width
 * @param outHeight Output screen height
 */
static void SetupCharacterSceneViewport(int& outWidth, int& outHeight)
{
    vec3_t pos;
    Vector(9758.0f, 18913.0f, 675.0f, pos);

    MoveMainCamera();

    glColor3f(1.f, 1.f, 1.f);
    outHeight = REFERENCE_HEIGHT;
    outWidth = GetScreenWidth();

    SetClearColor(0.f, 0.f, 0.f, 1.f);
    BeginOpengl(0, 25, REFERENCE_WIDTH, 430);

    // Build global frustum arrays for TestFrustrum/TestFrustrum2D
    // Must be called after BeginOpengl (needs GL matrices) in every scene that renders terrain/objects
    {
        vec3_t cameraPos;
        VectorCopy(g_Camera.Position, cameraPos);
        CreateFrustrum((float)outWidth / (float)REFERENCE_WIDTH, 430.f / (float)REFERENCE_HEIGHT, cameraPos);
    }

    CameraProjection::ScreenToWorldRay(g_Camera, MouseX, MouseY, MouseTarget);

    // Reset character positions and lighting
    for (int i = 0; i < MAX_CHARACTERS_PER_ACCOUNT; i++)
    {
        CharactersClient[i].Object.Position[2] = 163.0f;
        Vector(0.0f, 0.0f, 0.0f, CharactersClient[i].Object.Light);
    }
}

/**
 * @brief Applies lighting to the currently selected character.
 */
static void ApplySelectedCharacterLighting()
{
    if (SelectedHero == -1)
        return;

    OBJECT* o = &CharactersClient[SelectedHero].Object;
    if (!o->Live)
        return;

    EnableAlphaBlend();
    vec3_t Light;
    Vector(1.0f, 1.0f, 1.0f, Light);
    Vector(1.0f, 1.0f, 1.0f, o->Light);
    AddTerrainLight(o->Position[0], o->Position[1], Light, 1, PrimaryTerrainLight);
    DisableAlphaBlend();
}

/**
 * @brief Renders all 3D elements for the character selection scene.
 */
static void RenderCharacterScene3D()
{
    // DXP-16 increment 1: terrain has a real D3D11 path now -- call unconditionally.
    // DXP-16 increment 2: RenderObjects() (BMD static world meshes) joins it.
    // DXP-16 increment 3: RenderCharactersClient()/RenderMount() join it too (see LoginScene.cpp's
    if (ClassicSelection::Enabled())
        ClassicSelection::DrawBackdrop();
    else
    {
        RenderTerrain(false);
        RenderObjects();
    }
    RenderCharactersClient();
    RenderMount();

    if (!CUIMng::Instance().IsCursorOnUI())
        Input::Selection::SelectObjects();

    RenderBlurs();
    RenderJoints();
    RenderEffects();
    ThePetProcess().RenderPets();
    if (!ClassicSelection::Enabled())
    {
        RenderBoids();
        RenderObjects_AfterCharacter();
    }
    CheckSprites();
}

/**
 * @brief Renders special effects for the selected character (aurora, particles).
 */
static void RenderSelectedCharacterEffects()
{
    if (SelectedHero == -1)
        return;

    OBJECT* o = &CharactersClient[SelectedHero].Object;
    if (!o->Live)
        return;

    // Aurora luminance pulses between (BASE - AMPLITUDE) and (BASE + AMPLITUDE)
    // with period ~2π / FREQUENCY ms.
    constexpr float AURORA_FREQUENCY = 0.0015f;
    constexpr float AURORA_AMPLITUDE = 0.3f;
    constexpr float AURORA_BASE_LUMINANCE = 0.5f;

    vec3_t vLight;
    Vector(1.0f, 1.0f, 1.f, vLight);
    float fLumi = sinf(WorldTime * AURORA_FREQUENCY) * AURORA_AMPLITUDE + AURORA_BASE_LUMINANCE;
    Vector(fLumi * vLight[0], fLumi * vLight[1], fLumi * vLight[2], vLight);

    EnableAlphaBlend();
    RenderTerrainAlphaBitmap(BITMAP_GM_AURORA, o->Position[0], o->Position[1], 1.8f, 1.8f, vLight, WorldTime * 0.01f);
    RenderTerrainAlphaBitmap(BITMAP_GM_AURORA, o->Position[0], o->Position[1], 1.2f, 1.2f, vLight, -WorldTime * 0.01f);
    DisableAlphaBlend();

    float Rotation = (int)WorldTime % 3600 / (float)10.f;
    Vector(0.15f, 0.15f, 0.15f, o->Light);
    CreateParticleFpsChecked(BITMAP_EFFECT, o->Position, o->Angle, o->Light, 4);
    CreateParticleFpsChecked(BITMAP_EFFECT, o->Position, o->Angle, o->Light, 5);

    g_csMapServer.SetHeroID((wchar_t*)CharactersClient[SelectedHero].ID);
}

/**
 * @brief Renders UI elements for character selection scene.
 */
static void RenderCharacterSceneUI()
{
    BeginSprite();
    RenderSprites();
    RenderParticles();
    RenderPoints();
    EndSprite();

    BeginBitmap();
    if (ClassicSelection::Enabled()) ClassicSelection::DrawGrass(5, 10);
    RenderInfomation();

#ifdef ENABLE_EDIT
    RenderDebugWindow();
#endif

    EndBitmap();
}

/**
 * @brief Main rendering function for the character selection scene.
 *
 * Orchestrates the complete rendering pipeline:
 * 1. Viewport setup and character positioning
 * 2. Character lighting application
 * 3. Character height adjustment
 * 4. 3D world rendering
 * 5. Selected character effects
 * 6. UI rendering
 *
 * @param hDC Device context (unused but required by interface)
 * @return true if rendering succeeded, false if scene not initialized
 */
bool NewRenderCharacterScene(HDC hDC)
{
    if (!InitCharacterScene)
    {
        return false;
    }
    if (CurrentProtocolState < RECEIVE_CHARACTERS_LIST)
    {
        return false;
    }

    FogEnable = !ClassicSelection::Enabled();

    int width, height;
    SetupCharacterSceneViewport(width, height);
    ApplySelectedCharacterLighting();
    RenderCharacterScene3D();
    if (!ClassicSelection::Enabled())
        RenderSelectedCharacterEffects();
    else if (SelectedHero >= 0 && SelectedHero < MAX_CHARACTERS_PER_ACCOUNT && CharactersClient[SelectedHero].Object.Live)
        g_csMapServer.SetHeroID(CharactersClient[SelectedHero].ID);

#ifdef _EDITOR
    if (CameraManager::Instance().GetCurrentMode() == CameraMode::FreeFly)
    {
        ICamera* spectated = CameraManager::Instance().GetSpectatedCamera();
        if (spectated)
            RenderFrustumWireframe(spectated->GetFrustum());
    }
#endif

    RenderCharacterSceneUI();

    // Handle option window in login/character scenes (can't use full g_pNewUISystem update)
    if (g_pNewUISystem->IsVisible(SEASON3B::INTERFACE_OPTION))
    {
        g_pOption->UpdateMouseEvent();
        g_pOption->UpdateKeyEvent();
        BeginBitmap();
        g_pOption->Render();
        EndBitmap();
    }

    EndOpengl();

    return true;
}
