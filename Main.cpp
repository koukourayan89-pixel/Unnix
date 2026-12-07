#include <android/log.h>
#include <imgui_impl_opengl3.h>
#include <unistd.h>
#include <thread>
#include <limits>
#include <xdl.h>
#include <KittyUtils.h>
#include <KittyMemory.h>
#include <Il2Cpp.h>
#include <SubstrateHook.h>
#include <CydiaSubstrate.h>
#include "Struct/Gui.hpp"
#include "Struct/MemoryPatches.h"
#include <Struct/main.h>
#include "fonts/FontAwesome6_solid.h"
#include "ImGui/Toggle.h"
#include "zygisk.hpp"
#include <jni.h>
#define STB_IMAGE_IMPLEMENTATION
#include "stb/stb_image.h"
#include "stb/laz.h"
#include "Chams.h"
#include "Struct/SilentAim.h"
#include <unistd.h>


// ZYGISK CONFIG

using zygisk::Api;
using zygisk::AppSpecializeArgs;
using zygisk::ServerSpecializeArgs;

void hack();

class MyModule : public zygisk::ModuleBase {
 public:
  void onLoad(Api *api, JNIEnv *env) override {
    this->api_ = api;
    this->env_ = env;
    genv = env;
  }
  void preAppSpecialize(AppSpecializeArgs *args) override {
    static constexpr const char *packages[] = {
      "com.dts.freefireth","com.dts.freefiremax"
    }; // GAME PACKAGE NAMES
    const char *process = env_->GetStringUTFChars(args->nice_name, nullptr);
    for (const auto *package: packages) {
      is_game_ = (strcmp(process, package) == 0);
      if (is_game_) {
        break;
      }
    }
    env_->ReleaseStringUTFChars(args->nice_name, process);
  }
  void postAppSpecialize(const AppSpecializeArgs *args) override {
    if (is_game_) {
       genv->GetJavaVM(&jvm);
      std::thread{hack}.detach();
    }
  }
 private:
  Api *api_ = nullptr;
  JNIEnv *env_ = nullptr;
  bool is_game_ = false;
};





static double TeleportTime = 0.0;
int TeleportOffTimer = 0;

// MENU CONFIG
static ImVec2 menuPos;
static bool initPos = false;
static float anim = 0.0f;
static float animSpeed = 0.03f;
static bool animFinished = false;

GLuint LazTexture = 0;
bool LazTextureLoaded = false;

void LoadLazTexture()
{
    if (LazTextureLoaded)
        return;

    int width, height, channels;

    unsigned char* data = stbi_load_from_memory(
        laz_jpg,
        laz_jpg_len,
        &width,
        &height,
        &channels,
        4
    );

    if (!data)
        return;

    glGenTextures(1, &LazTexture);
    glBindTexture(GL_TEXTURE_2D, LazTexture);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    glTexImage2D(
        GL_TEXTURE_2D,
        0,
        GL_RGBA,
        width,
        height,
        0,
        GL_RGBA,
        GL_UNSIGNED_BYTE,
        data
    );

    stbi_image_free(data);

    LazTextureLoaded = true;
}


static ImVec4 AccentColor = ImVec4(0.0f, 1.0f, 0.0f, 1.0f);

bool ToggleSwitch(const char* id, bool* v)
{
    ImVec2 p = ImGui::GetCursorScreenPos();
    ImDrawList* draw = ImGui::GetWindowDrawList();

    float height = ImGui::GetFrameHeight();
    float width  = height * 1.9f;
    float radius = height * 0.50f;

    ImGui::InvisibleButton(id, ImVec2(width, height));
    if (ImGui::IsItemClicked())
        *v = !*v;

    float t = *v ? 1.0f : 0.0f;


    ImU32 col_bg = ImGui::GetColorU32(
    *v ? AccentColor
       : ImVec4(0.30f, 0.30f, 0.30f, 1.0f));

    draw->AddRectFilled(p, ImVec2(p.x + width, p.y + height), col_bg, height * 0.5f);
    draw->AddCircleFilled(
        ImVec2(p.x + radius + t * (width - radius * 2.0f), p.y + radius),
        radius - 1.5f,
        IM_COL32(255,255,255,255)
    );

    return true;
}


bool ToggleSwitchFloat(const char* id, bool* v)
{
    ImVec2 p = ImGui::GetCursorScreenPos();
    ImDrawList* draw = ImGui::GetWindowDrawList();


    float scale  = 1.35f;
    float height = ImGui::GetFrameHeight() * scale;
    float width  = height * 2.0f;
    float radius = height * 0.50f;

    ImGui::InvisibleButton(id, ImVec2(width, height));
    if (ImGui::IsItemClicked())
        *v = !*v;

    float t = *v ? 1.0f : 0.0f;

    // ===== ألوان جديدة =====
    ImU32 col_bg = ImGui::GetColorU32(
        *v ? ImVec4(0.15f, 0.75f, 0.25f, 1.0f)
           : ImVec4(0.25f, 0.25f, 0.25f, 1.0f));


    draw->AddRectFilled(
        p,
        ImVec2(p.x + width, p.y + height),
        col_bg,
        height * 0.5f
    );


    draw->AddCircleFilled(
        ImVec2(p.x + radius + t * (width - radius * 2.0f), p.y + radius),
        radius - 2.0f,
        IM_COL32(255,255,255,255)
    );

    return true;
}






static ImVec2 tapPos(50, 50);
static bool HideFullMenu = false;
static bool fourFingerPressed = false;

static double lastTapTime = 0.0;
const double doubleTapDelay = 0.25;

static bool CloseGui = false;


static bool HideGui = false;

bool BlockUnityTouch = false;



void SetModernPurpleTheme()
{
    ImGuiStyle* style = &ImGui::GetStyle();

    style->Alpha = 1.0f;
    style->WindowRounding = 8.0f;
    style->ChildRounding = 6.0f;
    style->FrameRounding = 4.0f;
    style->PopupRounding = 6.0f;
    style->ScrollbarRounding = 6.0f;
    style->GrabRounding = 4.0f;
    style->TabRounding = 6.0f;

    style->WindowBorderSize = 1.0f;
    style->ChildBorderSize = 1.0f;
    style->FrameBorderSize = 1.0f;

    style->FramePadding = ImVec2(6, 6);
    style->ItemSpacing = ImVec2(8, 8);

    ImVec4* colors = style->Colors;
    colors[ImGuiCol_WindowBg]           = ImVec4(0.06f, 0.06f, 0.06f, 1.00f);
    colors[ImGuiCol_ChildBg]            = ImVec4(0.08f, 0.08f, 0.08f, 1.00f);
    colors[ImGuiCol_PopupBg]            = ImVec4(0.08f, 0.08f, 0.08f, 1.00f);
    colors[ImGuiCol_Border]             = ImVec4(0.20f, 0.20f, 0.20f, 0.50f);
    colors[ImGuiCol_FrameBg]            = ImVec4(0.12f, 0.12f, 0.12f, 1.00f);
    colors[ImGuiCol_FrameBgHovered]     = ImVec4(0.18f, 0.18f, 0.18f, 1.00f);
    colors[ImGuiCol_FrameBgActive]      = ImVec4(0.24f, 0.24f, 0.24f, 1.00f);
    colors[ImGuiCol_TitleBg]            = ImVec4(0.06f, 0.06f, 0.06f, 1.00f);
    colors[ImGuiCol_TitleBgActive]      = ImVec4(0.06f, 0.06f, 0.06f, 1.00f);
    colors[ImGuiCol_MenuBarBg]          = ImVec4(0.06f, 0.06f, 0.06f, 1.00f);
    colors[ImGuiCol_ScrollbarBg]        = ImVec4(0.06f, 0.06f, 0.06f, 1.00f);
    colors[ImGuiCol_ScrollbarGrab]      = ImVec4(1.00f, 1.00f, 1.00f, 1.00f);
    colors[ImGuiCol_ScrollbarGrabHovered] = ImVec4(1.00f, 1.00f, 1.00f, 0.80f);
    colors[ImGuiCol_ScrollbarGrabActive] = ImVec4(1.00f, 1.00f, 1.00f, 1.00f);
    colors[ImGuiCol_CheckMark]          = ImVec4(1.00f, 1.00f, 1.00f, 1.00f);
    colors[ImGuiCol_SliderGrab]         = ImVec4(1.00f, 1.00f, 1.00f, 1.00f);
    colors[ImGuiCol_SliderGrabActive]   = ImVec4(1.00f, 1.00f, 1.00f, 0.80f);
    colors[ImGuiCol_Button]             = ImVec4(0.12f, 0.12f, 0.12f, 1.00f);
    colors[ImGuiCol_ButtonHovered]      = ImVec4(0.24f, 0.24f, 0.24f, 1.00f);
    colors[ImGuiCol_ButtonActive]       = ImVec4(1.00f, 1.00f, 1.00f, 1.00f);
    colors[ImGuiCol_Header]             = ImVec4(0.12f, 0.12f, 0.12f, 1.00f);
    colors[ImGuiCol_HeaderHovered]      = ImVec4(0.24f, 0.24f, 0.24f, 1.00f);
    colors[ImGuiCol_HeaderActive]       = ImVec4(1.00f, 1.00f, 1.00f, 1.00f);
    colors[ImGuiCol_Text]               = ImVec4(1.00f, 1.00f, 1.00f, 1.00f);
    colors[ImGuiCol_TextDisabled]       = ImVec4(0.50f, 0.50f, 0.50f, 1.00f);
}




UnityEngine_Touch_Fields (*old_GetTouch)(int index);

UnityEngine_Touch_Fields hook_GetTouch(int index)
{
    if (BlockUnityTouch)
    {
        UnityEngine_Touch_Fields fake{};
        fake.m_Phase = TouchPhase::Canceled;
        return fake;
    }

    return old_GetTouch(index);
}




void *getRealAddr(ulong offset) {
    return reinterpret_cast<void*>(il2cpp_base + offset);
};

namespace Settings
{
    static int Tab = 1;
}



static bool LastAutoFire2 = false;
static bool LastUnderground = false;
bool clearMousePos = true;
bool initImGui = false;

inline EGLBoolean (*old_eglSwapBuffers)(EGLDisplay dpy, EGLSurface surface);


inline EGLBoolean hook_eglSwapBuffers(EGLDisplay dpy, EGLSurface surface) {
    eglQuerySurface(dpy, surface, EGL_WIDTH, &g_GlWidth);
    eglQuerySurface(dpy, surface, EGL_HEIGHT, &g_GlHeight);

    if (!g_IsSetup) {
        prevWidth = g_GlWidth;
        prevHeight = g_GlHeight;
        SetupImgui();
        LoadLazTexture();
        g_IsSetup = true;
    }
    
    //std::thread(RotateEnemyVoid).detach();
    



if (LastUnderground != Underground) {
    Rotate2 = Underground;
    LastUnderground = Underground;
}



static bool LastAutoFire = false;
static bool LastAutoFire2 = false;

if (AutoFire && !LastAutoFire)
    AutoFire2 = false;
else if (AutoFire2 && !LastAutoFire2)
    AutoFire = false;

LastAutoFire = AutoFire;
LastAutoFire2 = AutoFire2;

// AimKill methods — exclusive (one kill path at a time)
static bool LastAimKill = false, LastAimKill360 = false, LastAimKillSend = false;
static bool LastSafeAimkill = false, LastAimKillCHM = false, LastAutoKillV2 = false;
if (AimKill && !LastAimKill) { AimKill360 = AimKillSend = SafeAimkill = AimKillCHM9M9 = AutoKillV2 = false; }
else if (AimKill360 && !LastAimKill360) { AimKill = AimKillSend = SafeAimkill = AimKillCHM9M9 = AutoKillV2 = false; }
else if (AimKillSend && !LastAimKillSend) { AimKill = AimKill360 = SafeAimkill = AimKillCHM9M9 = AutoKillV2 = false; }
else if (SafeAimkill && !LastSafeAimkill) { AimKill = AimKill360 = AimKillSend = AimKillCHM9M9 = AutoKillV2 = false; }
else if (AutoKillV2 && !LastAutoKillV2) { AimKill = AimKill360 = AimKillSend = SafeAimkill = AimKillCHM9M9 = false; }
else if (AimKillCHM9M9 && !LastAimKillCHM) { AimKill = AimKill360 = AimKillSend = SafeAimkill = AutoKillV2 = false; }
LastAimKill = AimKill; LastAimKill360 = AimKill360; LastAimKillSend = AimKillSend;
LastSafeAimkill = SafeAimkill; LastAimKillCHM = AimKillCHM9M9; LastAutoKillV2 = AutoKillV2;
    

    ImGuiIO &io = ImGui::GetIO();
    SetModernPurpleTheme();
    

    
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplAndroid_NewFrame(g_GlWidth, g_GlHeight);
    ImGui::NewFrame();



    // TOUCH CONFIG
int touchCount = (((int (*)())(Class_Input__get_touchCount))());
// ===== 4 FINGERS TOGGLE MENU =====
if (touchCount >= 4)
{
    if (!fourFingerPressed)
    {
        HideFullMenu = !HideFullMenu;
        fourFingerPressed = true;
    }
}
else
{
    fourFingerPressed = false;
}

if (touchCount > 0) {
    UnityEngine_Touch_Fields touch = old_GetTouch(0);

    float reverseY = io.DisplaySize.y - touch.m_Position.fields.y;

    if (touch.m_Phase == TouchPhase::Began ||
        touch.m_Phase == TouchPhase::Moved ||
        touch.m_Phase == TouchPhase::Stationary)
    {
        io.MousePos = ImVec2(touch.m_Position.fields.x, reverseY);
        io.MouseDown[0] = true;
    }
    else
    {
        io.MouseDown[0] = false;
    }
}
else
{
    io.MouseDown[0] = false;
}

// FIX GAME TOUCH
BlockUnityTouch = io.WantCaptureMouse;
    
    DrawESP(g_GlWidth, g_GlHeight);


    
if (!HideFullMenu)
{
    if (anim < 1.0f)
        anim += animSpeed;
    if (anim > 1.0f)
        anim = 1.0f;
}
else
{
    anim = 0.0f;
}

if (!HideFullMenu && CloseGui)
{
    ImVec2 windowSize(120, 120);

    ImGui::SetNextWindowPos(tapPos, ImGuiCond_Always);
    ImGui::SetNextWindowSize(windowSize, ImGuiCond_Always);


    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);

    ImGui::Begin("##TapToOpen", nullptr,
        ImGuiWindowFlags_NoTitleBar |
        ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_NoCollapse |
        ImGuiWindowFlags_NoSavedSettings |
        ImGuiWindowFlags_NoScrollbar |
        ImGuiWindowFlags_NoBackground
    );

    ImDrawList* draw = ImGui::GetWindowDrawList();
    ImVec2 winPos = ImGui::GetWindowPos();


    float margin = 4.0f; 
    float radius = (windowSize.x * 0.5f) - margin;

    ImVec2 center(
        winPos.x + windowSize.x * 0.5f,
        winPos.y + windowSize.y * 0.5f
    );

    ImGui::InvisibleButton("circle_btn", windowSize);

    ImVec2 imageMin(
        center.x - radius,
        center.y - radius
    );

    ImVec2 imageMax(
        center.x + radius,
        center.y + radius
    );

    // خلفية دائرية
    draw->AddCircleFilled(
        center,
        radius,
        IM_COL32(25, 25, 25, 230)
    );

    // الصورة الدائرية
    draw->AddImageRounded(
        (ImTextureID)(uintptr_t)LazTexture,
        imageMin,
        imageMax,
        ImVec2(0, 0),
        ImVec2(1, 1),
        IM_COL32_WHITE,
        radius
    );

    // إطار خارجي
    draw->AddCircle(
        center,
        radius,
        ImGui::ColorConvertFloat4ToU32(AccentColor),
        64,
        3.0f
    );

    ImVec2 mousePos = ImGui::GetIO().MousePos;

    if (ImGui::IsMouseClicked(ImGuiMouseButton_Left))
    {
        if (mousePos.x >= center.x - radius &&
            mousePos.x <= center.x + radius &&
            mousePos.y >= center.y - radius &&
            mousePos.y <= center.y + radius)
        {
            double now = ImGui::GetTime();

            if (now - lastTapTime < doubleTapDelay)
                CloseGui = false;

            lastTapTime = now;
        }
    }

    if (ImGui::IsItemActive() &&
        ImGui::IsMouseDragging(ImGuiMouseButton_Left))
    {
        ImVec2 delta = ImGui::GetIO().MouseDelta;

        tapPos.x += delta.x;
        tapPos.y += delta.y;
    }

    ImGui::End();

    // 2. استرجاع الإعدادات الافتراضية حتى لا تتأثر باقي النوافذ
    ImGui::PopStyleVar(2);
}

else if (!HideFullMenu)
{

    
                ImGui::SetNextWindowSize(ImVec2((float) g_GlWidth * 0.34f, (float) g_GlHeight * 0.54f), ImGuiCond_Once);
static int Tab = 0;

float targetW = 930.0f;
float targetH = 625.0f;


ImVec2 startPos(0, 0);


ImVec2 endPos(
    (g_GlWidth - targetW) * 0.5f,
    (g_GlHeight - targetH) * 0.5f
);

if (!animFinished)
{
    ImVec2 start(0, 0);

    ImVec2 end(
        (g_GlWidth - 930.0f) * 0.5f,
        (g_GlHeight - 625.0f) * 0.5f
    );

    menuPos.x = start.x + (end.x - start.x) * anim;
    menuPos.y = start.y + (end.y - start.y) * anim;

    if (anim >= 1.0f)
        animFinished = true;
}

// تكبير تدريجي (zoom effect)
float scale = (animFinished ? 1.0f : (0.3f + 0.7f * anim));

if (!animFinished)
{
    ImGui::SetNextWindowPos(menuPos, ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(targetW * scale, targetH * scale), ImGuiCond_Always);
}
else
{
ImGui::SetNextWindowSize(ImVec2(targetW, targetH), ImGuiCond_Once);
}

bool GuiOpened = true;

ImGui::Begin(" UNNIXX LM9R9B  ", &GuiOpened, ImGuiWindowFlags_NoCollapse);
// 1. اسم البانيل: خط كبير + لون أحمر
ImGui::SetWindowFontScale(1.5f); // كبر الخط
ImGui::TextColored(ImVec4(1.0f, 0.0f, 0.0f, 1.0f), "Unnnix X cheat"); // أحمر
ImGui::SetWindowFontScale(1.0f); // رجع الخط للعادي

// 2. الجملة اللي تحتو: خط عادي + لون أبيض
ImGui::TextColored(ImVec4(1.0f, 1.0f, 1.0f, 1.0f), "TEST VR IMGUI"); // أبيض
if (animFinished)
{
    if (ImGui::IsWindowHovered() &&
        ImGui::IsMouseDragging(ImGuiMouseButton_Left))
    {
        menuPos = ImGui::GetWindowPos();
    }
}
CloseGui = !GuiOpened;
{
    ImGui::BeginChild("##sidebar", ImVec2(200, 0), true);
// 1. تغيير ستايل الأزرار (خلفية غامقة + حدود + تدوير)
ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 6.0f);
ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 1.0f);
ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0.3f, 0.3f, 0.3f, 1.0f));
ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.2f, 0.2f, 0.2f, 1.0f));

// 2. عنوان NAVIGATION
ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.7f, 1.0f), "- IMGUI -");
ImGui::Spacing();

// 3. الأزرار (مع تغيير اللون إلا كان التاب مفتوح)
ImVec4 activeColor = ImVec4(0.0f, 0.5f, 1.0f, 1.0f); // لون أزرق للتاب المفتوح
ImVec4 normalColor = ImVec4(0.1f, 0.1f, 0.1f, 1.0f); // لون غامق للعادي

ImGui::PushStyleColor(ImGuiCol_Button, (Tab == 0) ? activeColor : normalColor);
if (ImGui::Button(ICON_FA_CROSSHAIRS "  Aimbot", ImVec2(180, 45))) Tab = 0;
ImGui::PopStyleColor();

ImGui::PushStyleColor(ImGuiCol_Button, (Tab == 1) ? activeColor : normalColor);
if (ImGui::Button(ICON_FA_EYE "  Visuals", ImVec2(180, 45))) Tab = 1;
ImGui::PopStyleColor();

ImGui::PushStyleColor(ImGuiCol_Button, (Tab == 2) ? activeColor : normalColor);
if (ImGui::Button(ICON_FA_FILE "  Memory", ImVec2(180, 45))) Tab = 2;
ImGui::PopStyleColor();

ImGui::PushStyleColor(ImGuiCol_Button, (Tab == 3) ? activeColor : normalColor);
if (ImGui::Button(ICON_FA_BOLT "  Brutal", ImVec2(180, 45))) Tab = 3;
ImGui::PopStyleColor();

ImGui::PushStyleColor(ImGuiCol_Button, (Tab == 4) ? activeColor : normalColor);
if (ImGui::Button(ICON_FA_MAGIC "  Misc", ImVec2(180, 45))) Tab = 4;
ImGui::PopStyleColor();

ImGui::PushStyleColor(ImGuiCol_Button, (Tab == 5) ? activeColor : normalColor);
//if (ImGui::Button(ICON_FA_COG "  Config", ImVec2(180, 45))) Tab = 5;
ImGui::PopStyleColor();

ImGui::PushStyleColor(ImGuiCol_Button, (Tab == 6) ? activeColor : normalColor);
if (ImGui::Button(ICON_FA_INFO "  Info", ImVec2(180, 45))) Tab = 6;
ImGui::PopStyleColor();

// 4. رجع الستايل للعادي
ImGui::PopStyleVar(2);
ImGui::PopStyleColor();

// 5. النص ديال التحت
ImGui::Spacing();
ImGui::Separator();
ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1.0f), "UniixXIiiaas");
ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1.0f), "----  ----");
    ImGui::EndChild();

    ImGui::SameLine();

    ImGui::BeginChild("##content", ImVec2(0,0), true);
    // ===== Exploits: كاتبان غير ف AimBot, Settings, Trigger =====
if (Tab == 0 || Tab == 7 || Tab == 8) {
    if (ImGui::CollapsingHeader("Exploits", ImGuiTreeNodeFlags_DefaultOpen)) {
        
        // زر AimBot
        if (Tab == 0) {
            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.0f, 0.0f, 0.0f, 1.0f));
            if (ImGui::Button("AimBot", ImVec2(100, 35))) Tab = 0;
            ImGui::PopStyleColor(2);
        } else {
            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.15f, 0.15f, 0.15f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
            if (ImGui::Button("AimBot", ImVec2(100, 35))) Tab = 0;
            ImGui::PopStyleColor(2);
        }

        ImGui::SameLine();

        // زر Settings
        if (Tab == 7) {
            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.0f, 0.0f, 0.0f, 1.0f));
            if (ImGui::Button("Settings", ImVec2(100, 35))) Tab = 7;
            ImGui::PopStyleColor(2);
        } else {
            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.15f, 0.15f, 0.15f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
            if (ImGui::Button("Settings", ImVec2(100, 35))) Tab = 7;
            ImGui::PopStyleColor(2);
        }

        ImGui::SameLine();

        // زر Trigger
        if (Tab == 8) {
            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.0f, 0.0f, 0.0f, 1.0f));
            if (ImGui::Button("Trigger", ImVec2(100, 35))) Tab = 8;
            ImGui::PopStyleColor(2);
        } else {
            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.15f, 0.15f, 0.15f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
            if (ImGui::Button("Trigger", ImVec2(100, 35))) Tab = 8;
            ImGui::PopStyleColor(2);
        }
    }
    ImGui::Separator();
}
    if (Tab == 0) { 

    // ===== Enable Functions =====
    ImGui::BeginChild("##enable_child", ImVec2(0, 60), true);
    ImGui::PushStyleColor(ImGuiCol_FrameBg, (Enable) ? ImVec4(1.0f, 0.0f, 0.0f, 1.0f) : ImVec4(0.3f, 0.3f, 0.3f, 1.0f));
    ImGui::Checkbox("Enable Functions", &Enable);
    ImGui::PopStyleColor();
    ImGui::EndChild();

    ImGui::Spacing();
    ImGui::Separator();

    // ===== جوج أعمدة =====
    ImGui::Columns(2, "aimbot_columns", true);

    // ===== العمود 1: AIMBOT TYPE =====
    ImGui::TextColored(ImVec4(0.0f, 0.5f, 1.0f, 1.0f), "AIMBOT TYPE");
    ImGui::Spacing();

    ImGui::PushStyleColor(ImGuiCol_CheckMark, ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_FrameBg, (AimbotRage) ? ImVec4(1.0f, 0.0f, 0.0f, 1.0f) : ImVec4(0.3f, 0.3f, 0.3f, 1.0f));
    ImGui::Checkbox("Aimbot Rage", &AimbotRage);
    ImGui::PopStyleColor(2);

    ImGui::PushStyleColor(ImGuiCol_CheckMark, ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_FrameBg, (AimVisible) ? ImVec4(1.0f, 0.0f, 0.0f, 1.0f) : ImVec4(0.3f, 0.3f, 0.3f, 1.0f));
    ImGui::Checkbox("Aim Visible", &AimVisible);
    ImGui::PopStyleColor(2);

    ImGui::PushStyleColor(ImGuiCol_CheckMark, ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_FrameBg, (IgnoreKnocked) ? ImVec4(1.0f, 0.0f, 0.0f, 1.0f) : ImVec4(0.3f, 0.3f, 0.3f, 1.0f));
    ImGui::Checkbox("Ignore Knocked", &IgnoreKnocked);
    ImGui::PopStyleColor(2);

    ImGui::NextColumn(); // نروحو للعمود 2

    // ===== العمود 2: AIM CONFIG =====
   // ImGui::TextColored(ImVec4(0.0f, 0.5f, 1.0f, 1.0f), "AIM CONFIG");
    ImGui::Spacing();

    ImGui::PushStyleColor(ImGuiCol_CheckMark, ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_FrameBg, (AutoFire) ? ImVec4(1.0f, 0.0f, 0.0f, 1.0f) : ImVec4(0.3f, 0.3f, 0.3f, 1.0f));
  //  ImGui::Checkbox("Auto Fire", &AutoFire);
  //  ImGui::PopStyleColor(2);
    ImGui::SameLine();
//    ImGui::Text("FAST");
    ImGui::SameLine();
    ImGui::SetNextItemWidth(150);
  //  ImGui::SliderInt("##FireRate", &FireRatee, 100, 800);
    ImGui::SameLine();
  //  ImGui::Text("SLOW");

    ImGui::PushStyleColor(ImGuiCol_CheckMark, ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_FrameBg, (AimMagnet) ? ImVec4(1.0f, 0.0f, 0.0f, 1.0f) : ImVec4(0.3f, 0.3f, 0.3f, 1.0f));
  //  ImGui::Checkbox("Aim Magnet", &AimMagnet);
    ImGui::PopStyleColor(2);

    ImGui::PushStyleColor(ImGuiCol_CheckMark, ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_FrameBg, (AimSilent2) ? ImVec4(1.0f, 0.0f, 0.0f, 1.0f) : ImVec4(0.3f, 0.3f, 0.3f, 1.0f));
  //  ImGui::Checkbox("Aim Silent", &AimSilent2);
    ImGui::PopStyleColor(2);

    ImGui::SetNextItemWidth(150);
  //  ImGui::Combo("Silent Target", &SilentTarget, SilentPos, IM_ARRAYSIZE(SilentPos));

    ImGui::Columns(1); // نرجعو لعمود واحد

    // ===== Aim Config (Fov + Aim Type) =====
    ImGui::Spacing();
    ImGui::Separator();
  //  ImGui::Text("Aim Config:");
    
    ImGui::SetNextItemWidth(150);
 //   ImGui::Combo("Aim When", &AimWhen, "Fire&Scope\0Always\0Scope\0");
    ImGui::SetNextItemWidth(150);
  //  ImGui::Combo("Aim Target", &AimTarget, "Head\0Chest\0Neck\0");
    
    ImGui::SetNextItemWidth(150);
  //  ImGui::SliderInt("Fov Rate", &FovRate, 100, 800);
//    ImGui::SetNextItemWidth(150);
    //ImGui::SliderInt("Distance", &Distance, 100, 800);
}
if (Tab == 8) { // TRIGGER
    ImGui::Text("%s TRIGGER", ICON_FA_BOLT);
    ImGui::Separator();
    ImGui::Spacing();

    ImGui::PushStyleColor(ImGuiCol_CheckMark, ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_FrameBg, (AutoFire) ? ImVec4(1.0f, 0.0f, 0.0f, 1.0f) : ImVec4(0.3f, 0.3f, 0.3f, 1.0f));
    ImGui::Checkbox("Auto Fire", &AutoFire);
    ImGui::PopStyleColor(2);
    ImGui::SameLine();
    ImGui::Text("FAST");
    ImGui::SameLine();
    ImGui::SetNextItemWidth(150);
    ImGui::SliderInt("##FireRate", &FireRatee, 100, 800);
    ImGui::SameLine();
    ImGui::Text("SLOW");

    ImGui::PushStyleColor(ImGuiCol_CheckMark, ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_FrameBg, (AimMagnet) ? ImVec4(1.0f, 0.0f, 0.0f, 1.0f) : ImVec4(0.3f, 0.3f, 0.3f, 1.0f));
    ImGui::Checkbox("Aim Magnet", &AimMagnet);
    ImGui::PopStyleColor(2);

    // ===== Aim Silent (New) =====
ImGui::PushStyleColor(ImGuiCol_CheckMark, ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
ImGui::PushStyleColor(ImGuiCol_FrameBg, (AimSilentEnabled) ? ImVec4(1.0f, 0.0f, 0.0f, 1.0f) : ImVec4(0.3f, 0.3f, 0.3f, 1.0f));
ImGui::Checkbox("Aim Silent", &AimSilentEnabled);
ImGui::PopStyleColor(2);
    
}
if (Tab == 7) { // SETTINGS
    ImGui::Text("%s SETTINGS", ICON_FA_COG);
    ImGui::Separator();
    ImGui::Spacing();

    ImGui::TextColored(ImVec4(0.0f, 0.5f, 1.0f, 1.0f), "AIM CONFIG");
    ImGui::Spacing();

    ImGui::SetNextItemWidth(150);
    ImGui::Combo("Aim When", &AimWhen, "Fire&Scope\0Always\0Scope\0");
    ImGui::SetNextItemWidth(150);
    ImGui::Combo("Aim Target", &AimTarget, "Head\0Chest\0Neck\0");
    ImGui::SetNextItemWidth(150);
    ImGui::SliderInt("Fov Rate", &FovRate, 100, 800);
    ImGui::SetNextItemWidth(150);
    ImGui::SliderInt("Distance", &Distance, 100, 800);
    

}
    if (Tab == 1) { // VISUALS
    ImGui::Text("%s VISUALS", ICON_FA_EYE);
    ImGui::Separator();

    // ===== جوج أعمدة =====
    ImGui::Columns(2, "visuals_columns", true);

    // ===== العمود 1: ESP TYPE =====
    ImGui::TextColored(ImVec4(0.0f, 0.5f, 1.0f, 1.0f), "ESP TYPE");
    ImGui::Spacing();

    ImGui::PushStyleColor(ImGuiCol_CheckMark, ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_FrameBg, (Config.ESP.Line) ? ImVec4(1.0f, 0.0f, 0.0f, 1.0f) : ImVec4(0.3f, 0.3f, 0.3f, 1.0f));
    ImGui::Checkbox("ESP Line", &Config.ESP.Line);
    ImGui::PopStyleColor(2);
    ImGui::SameLine();
    ImGui::SetNextItemWidth(100);
    ImGui::Combo("##LineMode", &LineBaseMode, LineBase, IM_ARRAYSIZE(LineBase));

    ImGui::PushStyleColor(ImGuiCol_CheckMark, ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_FrameBg, (Config.ESP.Box) ? ImVec4(1.0f, 0.0f, 0.0f, 1.0f) : ImVec4(0.3f, 0.3f, 0.3f, 1.0f));
    ImGui::Checkbox("ESP Box", &Config.ESP.Box);
    ImGui::PopStyleColor(2);
    ImGui::SameLine();
    ImGui::SetNextItemWidth(100);
    ImGui::Combo("##BoxStyle", &BoxStyleMode, BoxStyle, IM_ARRAYSIZE(BoxStyle));

    ImGui::PushStyleColor(ImGuiCol_CheckMark, ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_FrameBg, (EspSkeleton) ? ImVec4(1.0f, 0.0f, 0.0f, 1.0f) : ImVec4(0.3f, 0.3f, 0.3f, 1.0f));
    ImGui::Checkbox("ESP Skeleton", &EspSkeleton);
    ImGui::PopStyleColor(2);

    ImGui::NextColumn(); // نروحو للعمود 2

    // ===== العمود 2: ESP SETTINGS =====
    ImGui::TextColored(ImVec4(0.0f, 0.5f, 1.0f, 1.0f), "ESP SETTINGS");
    ImGui::Spacing();

    ImGui::PushStyleColor(ImGuiCol_CheckMark, ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_FrameBg, (Config.ESP.Health) ? ImVec4(1.0f, 0.0f, 0.0f, 1.0f) : ImVec4(0.3f, 0.3f, 0.3f, 1.0f));
    ImGui::Checkbox("Draw Health", &Config.ESP.Health);
    ImGui::PopStyleColor(2);

    ImGui::PushStyleColor(ImGuiCol_CheckMark, ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_FrameBg, (ShowHP) ? ImVec4(1.0f, 0.0f, 0.0f, 1.0f) : ImVec4(0.3f, 0.3f, 0.3f, 1.0f));
    ImGui::Checkbox("Show HealthPoint", &ShowHP);
    ImGui::PopStyleColor(2);

    ImGui::PushStyleColor(ImGuiCol_CheckMark, ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_FrameBg, (Config.ESP.Infos) ? ImVec4(1.0f, 0.0f, 0.0f, 1.0f) : ImVec4(0.3f, 0.3f, 0.3f, 1.0f));
    ImGui::Checkbox("Draw Infos", &Config.ESP.Infos);
    ImGui::PopStyleColor(2);

    ImGui::PushStyleColor(ImGuiCol_CheckMark, ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_FrameBg, (TargetLine) ? ImVec4(1.0f, 0.0f, 0.0f, 1.0f) : ImVec4(0.3f, 0.3f, 0.3f, 1.0f));
    ImGui::Checkbox("Draw TargetLine", &TargetLine);
    ImGui::PopStyleColor(2);

    ImGui::PushStyleColor(ImGuiCol_CheckMark, ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_FrameBg, (EnemyCount) ? ImVec4(1.0f, 0.0f, 0.0f, 1.0f) : ImVec4(0.3f, 0.3f, 0.3f, 1.0f));
    ImGui::Checkbox("Enemy Count", &EnemyCount);
    ImGui::PopStyleColor(2);

    ImGui::PushStyleColor(ImGuiCol_CheckMark, ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_FrameBg, (HideFov) ? ImVec4(1.0f, 0.0f, 0.0f, 1.0f) : ImVec4(0.3f, 0.3f, 0.3f, 1.0f));
    ImGui::Checkbox("Hide Fov", &HideFov);
    ImGui::PopStyleColor(2);

    // Slider ديال HP Size إلا كان ShowHP مفعّل
    if (ShowHP) {
        ImGui::SetNextItemWidth(150);
        ImGui::SliderFloat("HP Size", &HPFontSize, 5.0f, 25.0f, "%.1f");
    }

    ImGui::Columns(1); // نرجعو لعمود واحد

    // ===== Chams Menu =====
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::TextColored(ImVec4(0.0f, 0.5f, 1.0f, 1.0f), "CHAMS TYPES");
    ImGui::Spacing();
    
    ImGui::PushStyleColor(ImGuiCol_CheckMark, ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_FrameBg, (ChamsMenu) ? ImVec4(1.0f, 0.0f, 0.0f, 1.0f) : ImVec4(0.3f, 0.3f, 0.3f, 1.0f));
    ImGui::Checkbox("Chams Menu V1", &ChamsMenu);
    ImGui::PopStyleColor(2);
    
    ImGui::EndChild(); // سد الـ Child (إلا كنتي مستعملو)
}

if (Tab == 2) { // MEMORY
    ImGui::Text("%s MEMORY", ICON_FA_FILE);
    ImGui::Separator();

    // ===== جوج أعمدة =====
    ImGui::Columns(2, "memory_columns", true);

    // ===== العمود 1: FUNCTIONS =====
    ImGui::TextColored(ImVec4(0.0f, 0.5f, 1.0f, 1.0f), "FUNCTIONS");
    ImGui::Spacing();

    ImGui::PushStyleColor(ImGuiCol_CheckMark, ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_FrameBg, (NoReload) ? ImVec4(1.0f, 0.0f, 0.0f, 1.0f) : ImVec4(0.3f, 0.3f, 0.3f, 1.0f));
    ImGui::Checkbox("No Reload", &NoReload);
    ImGui::PopStyleColor(2);

    ImGui::PushStyleColor(ImGuiCol_CheckMark, ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_FrameBg, (CameraUp) ? ImVec4(1.0f, 0.0f, 0.0f, 1.0f) : ImVec4(0.3f, 0.3f, 0.3f, 1.0f));
    ImGui::Checkbox("Camera Up", &CameraUp);
    ImGui::PopStyleColor(2);

    ImGui::PushStyleColor(ImGuiCol_CheckMark, ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_FrameBg, (CameraFov) ? ImVec4(1.0f, 0.0f, 0.0f, 1.0f) : ImVec4(0.3f, 0.3f, 0.3f, 1.0f));
    ImGui::Checkbox("Camera Fov", &CameraFov);
    ImGui::PopStyleColor(2);
    ImGui::SameLine();
    ImGui::SetNextItemWidth(100);
    ImGui::SliderFloat("##CamFovRate", &CamFovRate, 1.0f, 4.0f, "%.1f");

    ImGui::NextColumn(); // نروحو للعمود 2

    // ===== العمود 2: FLOATING FUNCTIONS =====
    ImGui::TextColored(ImVec4(0.0f, 0.5f, 1.0f, 1.0f), "FLOATING FUNCTIONS");
    ImGui::Spacing();

    ImGui::PushStyleColor(ImGuiCol_CheckMark, ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_FrameBg, (WinSpeed) ? ImVec4(1.0f, 0.0f, 0.0f, 1.0f) : ImVec4(0.3f, 0.3f, 0.3f, 1.0f));
    ImGui::Checkbox("Speed Timer", &WinSpeed);
    ImGui::PopStyleColor(2);
    ImGui::SameLine();
    ImGui::SetNextItemWidth(100);
    ImGui::SliderFloat("##TimerTime", &TimerTime, 1.42f, 1.82f, "%.2f");

    ImGui::PushStyleColor(ImGuiCol_CheckMark, ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_FrameBg, (WinUnder) ? ImVec4(1.0f, 0.0f, 0.0f, 1.0f) : ImVec4(0.3f, 0.3f, 0.3f, 1.0f));
    ImGui::Checkbox("Under Map", &WinUnder);
    ImGui::PopStyleColor(2);
    ImGui::SameLine();
    ImGui::SetNextItemWidth(100);
    ImGui::SliderFloat("##UnderDepth", &UndergroundDepth, 0.1f, 1.5f, "%.1fm");

    ImGui::PushStyleColor(ImGuiCol_CheckMark, ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_FrameBg, (WinGhost) ? ImVec4(1.0f, 0.0f, 0.0f, 1.0f) : ImVec4(0.3f, 0.3f, 0.3f, 1.0f));
    ImGui::Checkbox("Ghost Hack", &WinGhost);
    ImGui::PopStyleColor(2);

    ImGui::PushStyleColor(ImGuiCol_CheckMark, ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_FrameBg, (WinTele) ? ImVec4(1.0f, 0.0f, 0.0f, 1.0f) : ImVec4(0.3f, 0.3f, 0.3f, 1.0f));
    ImGui::Checkbox("Teleport", &WinTele);
    ImGui::PopStyleColor(2);

    ImGui::PushStyleColor(ImGuiCol_CheckMark, ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_FrameBg, (WinMark) ? ImVec4(1.0f, 0.0f, 0.0f, 1.0f) : ImVec4(0.3f, 0.3f, 0.3f, 1.0f));
    ImGui::Checkbox("TeleMark", &WinMark);
    ImGui::PopStyleColor(2);

    ImGui::PushStyleColor(ImGuiCol_CheckMark, ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_FrameBg, (WinTPWall) ? ImVec4(1.0f, 0.0f, 0.0f, 1.0f) : ImVec4(0.3f, 0.3f, 0.3f, 1.0f));
    ImGui::Checkbox("TPWall", &WinTPWall);
    ImGui::PopStyleColor(2);

    ImGui::PushStyleColor(ImGuiCol_CheckMark, ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_FrameBg, (WinSasta) ? ImVec4(1.0f, 0.0f, 0.0f, 1.0f) : ImVec4(0.3f, 0.3f, 0.3f, 1.0f));
    ImGui::Checkbox("Fly Sasta", &WinSasta);
    ImGui::PopStyleColor(2);
    ImGui::SameLine();
    ImGui::SetNextItemWidth(100);
    ImGui::SliderFloat("##SastaSpeed", &FlySastaSpeed, 1.0f, 50.0f, "%.0fms");

    ImGui::PushStyleColor(ImGuiCol_CheckMark, ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_FrameBg, (WinFlyHack) ? ImVec4(1.0f, 0.0f, 0.0f, 1.0f) : ImVec4(0.3f, 0.3f, 0.3f, 1.0f));
  //  ImGui::Checkbox("Fly Hack OP", &WinFlyHack);
    ImGui::PopStyleColor(2);

    ImGui::PushStyleColor(ImGuiCol_CheckMark, ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_FrameBg, (WinTeleportRing) ? ImVec4(1.0f, 0.0f, 0.0f, 1.0f) : ImVec4(0.3f, 0.3f, 0.3f, 1.0f));
  //  ImGui::Checkbox("Teleport Ring", &WinTeleportRing);
    ImGui::PopStyleColor(2);

    ImGui::Columns(1); // نرجعو لعمود واحد
}
    
    if (Tab == 3) { // BRUTAL
    ImGui::Text("%s BRUTAL", ICON_FA_BOLT);
    ImGui::Separator();

    // ===== جوج أعمدة =====
    ImGui::Columns(2, "brutal_columns", true);

    // ===== العمود 1: AIM SILENT =====
   // ImGui::TextColored(ImVec4(0.0f, 0.5f, 1.0f, 1.0f), "AIM SILENT");
    ImGui::Spacing();

    ImGui::PushStyleColor(ImGuiCol_CheckMark, ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_FrameBg, (AimSilent2) ? ImVec4(1.0f, 0.0f, 0.0f, 1.0f) : ImVec4(0.3f, 0.3f, 0.3f, 1.0f));
   // ImGui::Checkbox("Aim Silent", &AimSilent2);
    ImGui::PopStyleColor(2);

    //ImGui::SetNextItemWidth(150);
   // ImGui::Combo("Silent Target", &SilentTarget, SilentPos, IM_ARRAYSIZE(SilentPos));

    ImGui::PushStyleColor(ImGuiCol_CheckMark, ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_FrameBg, (AutoFire) ? ImVec4(1.0f, 0.0f, 0.0f, 1.0f) : ImVec4(0.3f, 0.3f, 0.3f, 1.0f));
  //  ImGui::Checkbox("Auto Fire (Rage)", &AutoFire);
    ImGui::PopStyleColor(2);
    ImGui::SameLine();
  //  ImGui::Text("FAST");
    ImGui::SameLine();
    ImGui::SetNextItemWidth(150);
   // ImGui::SliderInt("##FireRate", &FireRatee, 100, 800);
    ImGui::SameLine();
 //   ImGui::Text("SLOW");

    ImGui::NextColumn(); // نروحو للعمود 2

    // ===== العمود 2: HELPERS =====
    ImGui::TextColored(ImVec4(0.0f, 0.5f, 1.0f, 1.0f), "HELPERS");
    ImGui::Spacing();

    ImGui::PushStyleColor(ImGuiCol_CheckMark, ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_FrameBg, (CoverKill) ? ImVec4(1.0f, 0.0f, 0.0f, 1.0f) : ImVec4(0.3f, 0.3f, 0.3f, 1.0f));
    ImGui::Checkbox("Cover Kill", &CoverKill);
    ImGui::PopStyleColor(2);

    ImGui::PushStyleColor(ImGuiCol_CheckMark, ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_FrameBg, (WinFlipPlayer) ? ImVec4(1.0f, 0.0f, 0.0f, 1.0f) : ImVec4(0.3f, 0.3f, 0.3f, 1.0f));
    ImGui::Checkbox("Flip Enemy", &WinFlipPlayer);
    ImGui::PopStyleColor(2);

    ImGui::PushStyleColor(ImGuiCol_CheckMark, ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_FrameBg, (FastSwitch) ? ImVec4(1.0f, 0.0f, 0.0f, 1.0f) : ImVec4(0.3f, 0.3f, 0.3f, 1.0f));
    ImGui::Checkbox("Fast Weapon Switch", &FastSwitch);
    ImGui::PopStyleColor(2);

    ImGui::PushStyleColor(ImGuiCol_CheckMark, ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_FrameBg, (AimMagnet) ? ImVec4(1.0f, 0.0f, 0.0f, 1.0f) : ImVec4(0.3f, 0.3f, 0.3f, 1.0f));
    //ImGui::Checkbox("Aim Magnet", &AimMagnet);
    ImGui::PopStyleColor(2);
    ImGui::SameLine();
    ImGui::SetNextItemWidth(150);
  //  ImGui::Combo("##MagnetTarget", &MagnetTarget, MagnetPos, IM_ARRAYSIZE(MagnetPos));

    ImGui::Columns(1); // نرجعو لعمود واحد
}
    if (Tab == 4) { // MISC
    ImGui::Text("%s MISC", ICON_FA_MAGIC);
    ImGui::Separator();

    // ===== جوج أعمدة =====
    ImGui::Columns(2, "misc_columns", true);

    // ===== العمود 1: GAME SETTINGS =====
    ImGui::TextColored(ImVec4(0.0f, 0.5f, 1.0f, 1.0f), "GAME SETTINGS");
    ImGui::Spacing();

    ImGui::PushStyleColor(ImGuiCol_CheckMark, ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_FrameBg, (FPS) ? ImVec4(1.0f, 0.0f, 0.0f, 1.0f) : ImVec4(0.3f, 0.3f, 0.3f, 1.0f));
    ImGui::Checkbox("Unlock 120 & 144 fps", &FPS);
    ImGui::PopStyleColor(2);

    ImGui::PushStyleColor(ImGuiCol_CheckMark, ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_FrameBg, (AspectHack) ? ImVec4(1.0f, 0.0f, 0.0f, 1.0f) : ImVec4(0.3f, 0.3f, 0.3f, 1.0f));
    ImGui::Checkbox("Screen Shift", &AspectHack);
    ImGui::PopStyleColor(2);
    ImGui::SameLine();
    ImGui::SetNextItemWidth(100);
    ImGui::SliderFloat("##Rate", &hackAspect, 1.0f, 2.2f, "%.1f");

    ImGui::PushStyleColor(ImGuiCol_CheckMark, ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_FrameBg, (WinEnable) ? ImVec4(1.0f, 0.0f, 0.0f, 1.0f) : ImVec4(0.3f, 0.3f, 0.3f, 1.0f));
    ImGui::Checkbox("Enable Functions (Float)", &WinEnable);
    ImGui::PopStyleColor(2);

    ImGui::PushStyleColor(ImGuiCol_CheckMark, ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_FrameBg, (GameTimer) ? ImVec4(1.0f, 0.0f, 0.0f, 1.0f) : ImVec4(0.3f, 0.3f, 0.3f, 1.0f));
    ImGui::Checkbox("Game Timer", &GameTimer);
    ImGui::PopStyleColor(2);

    ImGui::PushStyleColor(ImGuiCol_CheckMark, ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_FrameBg, (RealInvisible) ? ImVec4(1.0f, 0.0f, 0.0f, 1.0f) : ImVec4(0.3f, 0.3f, 0.3f, 1.0f));
    ImGui::Checkbox("Real Invisible", &RealInvisible);
    ImGui::PopStyleColor(2);

    ImGui::NextColumn(); // نروحو للعمود 2

    // ===== العمود 2: MOVEMENT =====
    ImGui::TextColored(ImVec4(0.0f, 0.5f, 1.0f, 1.0f), "MOVEMENT");
    ImGui::Spacing();

    ImGui::PushStyleColor(ImGuiCol_CheckMark, ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_FrameBg, (NoClip) ? ImVec4(1.0f, 0.0f, 0.0f, 1.0f) : ImVec4(0.3f, 0.3f, 0.3f, 1.0f));
    ImGui::Checkbox("No Clip", &NoClip);
    ImGui::PopStyleColor(2);
    ImGui::SameLine();
    ImGui::SetNextItemWidth(100);
    ImGui::SliderFloat("##NoClipSpeed", &NoClipSpeed, 10.0f, 100.0f, "%.0f");

    ImGui::Columns(1); // نرجعو لعمود واحد
}

    if(Tab == 5)
    {
        ImGui::Text("%s CONFIG", ICON_FA_COG);
        
        ImGui::BeginChild("##theme", ImVec2(0,150), true);
        ImGui::Text("ESP Config:");
        ImGui::ColorEdit4(
    "Line COLOR",
    (float*)&EspLineColor,
    ImGuiColorEditFlags_NoInputs  
    );
    ImGui::SameLine();
        ImGui::ColorEdit4(
    "Box COLOR",
    (float*)&EspBoxColor,
    ImGuiColorEditFlags_NoInputs  
    );
    ImGui::SameLine();
        ImGui::ColorEdit4(
    "FullBox COLOR",
    (float*)&EspFullBoxColor,
    ImGuiColorEditFlags_NoInputs  
    );
    ImGui::ColorEdit4(
    "Skeleton COLOR",
    (float*)&SkeletonColor,
    ImGuiColorEditFlags_NoInputs  
    );
    ImGui::SameLine();
        ImGui::ColorEdit4(
    "Fov COLOR",
    (float*)&FovColor,
    ImGuiColorEditFlags_NoInputs  
    );
    ImGui::SameLine();
        ImGui::ColorEdit4(
    "TargetLine COLOR",
    (float*)&TargetLineColor,
    ImGuiColorEditFlags_NoInputs  
    );
        
        
        
        
        
        
        
        ImGui::EndChild();
        
        ImGui::BeginChild("##theme1", ImVec2(0,110), true);
        ImGui::Text("Teleport Off Timer:");

ImGui::RadioButton("No Time", &TeleportOffTimer, 0);
ImGui::SameLine();

ImGui::RadioButton("0.25s", &TeleportOffTimer, 1);
ImGui::SameLine();

ImGui::RadioButton("0.50s", &TeleportOffTimer, 2);
        ImGui::EndChild();

        ImGui::BeginChild("##theme2", ImVec2(0,100), true);
        ImGui::Text("Menu Config:");
        ImGui::ColorEdit4(
    "MENU COLOR",
    (float*)&AccentColor,
    ImGuiColorEditFlags_NoInputs  
    );
        ImGui::SameLine();
        ImGui::Checkbox("Hide Menu (4 fingers)",&HideFullMenu);



        ImGui::EndChild();
    }
    if(Tab == 6)
    {
        ImGui::Text("%s INFO", ICON_FA_INFO);

        ImGui::BeginChild("##info", ImVec2(0,430), true);
        // ===== معلوماتك =====
ImGui::TextColored(ImVec4(1.0f, 0.0f, 0.0f, 1.0f), "UNNIXX X CHEAT"); // أحمر
ImGui::Separator();
ImGui::Spacing();

ImGui::TextColored(ImVec4(0.0f, 0.5f, 1.0f, 1.0f), "Telegram:"); // أزرق
ImGui::SameLine();
ImGui::Text("@UnixReeealll"); // بدل هادا بسميتك ف تيليغرام

// حيدنا YouTube

ImGui::TextColored(ImVec4(0.0f, 0.5f, 1.0f, 1.0f), "TikTok:");
ImGui::SameLine();
ImGui::Text("@unixx_forover3"); // بدل هادا بحساب تيك توك

ImGui::Spacing();
ImGui::Separator();
ImGui::Spacing();

ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1.0f), "Mod By: Unnixx"); // رمادي
ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1.0f), "Version: 1.0 Beta");
        

        ImGui::EndChild();
    }

    ImGui::EndChild();
        }
    ImGui::End();
    }
    
// Chams Menu
if (ChamsMenu)
{
    ImGui::SetNextWindowSize(ImVec2(440, 345), ImGuiCond_FirstUseEver);

    ImGui::Begin(
        ICON_FA_PAINT_BRUSH " Chams Menu",
        &ChamsMenu,
        ImGuiWindowFlags_NoCollapse
    );
    ImGui::BeginChild("##chams1", ImVec2(0,275), true);
    ImGui::TextColored(AccentColor, "Chams Types:");
    
    ImGui::Checkbox("Default    ", &def);
    ImGui::SameLine();
    ImGui::Checkbox("Shading ", &shading);
    
    ImGui::Checkbox("Wireframe", &wireframe);
    ImGui::SameLine();
    ImGui::Checkbox("Outline", &outline2);
    
    ImGui::Checkbox("Outline V2  ", &outline);
    ImGui::SameLine();
    ImGui::ColorEdit4(
    "  Color",
    (float*)&ChamsColor,
    ImGuiColorEditFlags_NoInputs  
    );
    
    ImGui::EndChild();

    ImGui::End();
}

// Floating Windows
if (WinSpeed) {
    
    ImGui::SetNextWindowSize(ImVec2(150, 100), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowBgAlpha(0.0f);

    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);

    ImGui::Begin("##SpeedTimer", nullptr,
        ImGuiWindowFlags_NoTitleBar |
        ImGuiWindowFlags_NoCollapse |
        ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_AlwaysAutoResize |
        ImGuiWindowFlags_NoSavedSettings
    );

   
    ImGui::SetWindowFontScale(1.2f);
    
    ImVec2 textPos = ImGui::GetCursorScreenPos();
    ImDrawList* draw = ImGui::GetWindowDrawList();
    
   
    draw->AddText(
        ImVec2(textPos.x + 2.0f, textPos.y + 2.0f),
        IM_COL32(0, 0, 0, 200),
        "Speed Timer"
    );
    
    
    ImGui::TextColored(ImVec4(1.0f, 0.95f, 0.3f, 1.0f), "Speed Timer");
    ImGui::SetWindowFontScale(1.0f);

   
    ImGui::Spacing();
    ImGui::Spacing(); 

    float windowWidth = ImGui::GetWindowWidth();
    float toggleHeight = ImGui::GetFrameHeight() * 1.35f;
    float toggleWidth = toggleHeight * 2.0f; 
    float posX = (windowWidth - toggleWidth) * 0.5f;
    
    ImGui::SetCursorPosX(posX);
    ToggleSwitchFloat("##SpeedTimerToggle", &SpeedTimer);

    ImGui::End();

    ImGui::PopStyleVar();
}




if (WinGhost) {
    
    ImGui::SetNextWindowSize(ImVec2(150, 100), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowBgAlpha(0.0f);

    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);

    ImGui::Begin("##GhostHack", nullptr,
        ImGuiWindowFlags_NoTitleBar |
        ImGuiWindowFlags_NoCollapse |
        ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_AlwaysAutoResize |
        ImGuiWindowFlags_NoSavedSettings
    );

   
    ImGui::SetWindowFontScale(1.2f);
    
    ImVec2 textPos = ImGui::GetCursorScreenPos();
    ImDrawList* draw = ImGui::GetWindowDrawList();
    
   
    draw->AddText(
        ImVec2(textPos.x + 2.0f, textPos.y + 2.0f),
        IM_COL32(0, 0, 0, 200),
        "Ghost Hack"
    );
    
    
    

ImGui::TextColored(ImVec4(1.0f, 0.95f, 0.3f, 1.0f), "Ghost Hack");
    ImGui::SetWindowFontScale(1.0f);

   
    ImGui::Spacing();
    ImGui::Spacing(); 

    float windowWidth = ImGui::GetWindowWidth();
    float toggleHeight = ImGui::GetFrameHeight() * 1.35f;
    float toggleWidth = toggleHeight * 2.0f; 
    float posX = (windowWidth - toggleWidth) * 0.5f;
    
    ImGui::SetCursorPosX(posX);
    ToggleSwitchFloat("##GhostHackToggle", &GhostHack);

    ImGui::End();

    ImGui::PopStyleVar();
}

if (WinSasta) {
    
    ImGui::SetNextWindowSize(ImVec2(150, 100), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowBgAlpha(0.0f);

    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);

    ImGui::Begin("##FlySasta", nullptr,
        ImGuiWindowFlags_NoTitleBar |
        ImGuiWindowFlags_NoCollapse |
        ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_AlwaysAutoResize |
        ImGuiWindowFlags_NoSavedSettings
    );

   
    ImGui::SetWindowFontScale(1.2f);
    
    ImVec2 textPos = ImGui::GetCursorScreenPos();
    ImDrawList* draw = ImGui::GetWindowDrawList();
    
   
    draw->AddText(
        ImVec2(textPos.x + 2.0f, textPos.y + 2.0f),
        IM_COL32(0, 0, 0, 200),
        "Sasta Fly"
    );
    
    
    

ImGui::TextColored(ImVec4(1.00f, 0.00f, 0.00f, 1.00f), "Sasta Fly");
    ImGui::SetWindowFontScale(1.0f);

   
    ImGui::Spacing();
    ImGui::Spacing(); 

    float windowWidth = ImGui::GetWindowWidth();
    float toggleHeight = ImGui::GetFrameHeight() * 1.35f;
    float toggleWidth = toggleHeight * 2.0f; 
    float posX = (windowWidth - toggleWidth) * 0.5f;
    
    ImGui::SetCursorPosX(posX);
    ToggleSwitchFloat("##FlySastaToggle", &FlySasta);

    ImGui::End();

    ImGui::PopStyleVar();
}

if (WinTeleportRing) {

    ImGui::SetNextWindowSize(ImVec2(170, 120), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowBgAlpha(0.0f);

    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);

    ImGui::Begin("##TeleportRing", nullptr,
        ImGuiWindowFlags_NoTitleBar |
        ImGuiWindowFlags_NoCollapse |
        ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_AlwaysAutoResize |
        ImGuiWindowFlags_NoSavedSettings
    );

    ImGui::SetWindowFontScale(1.2f);

    ImVec2 textPos = ImGui::GetCursorScreenPos();
    ImDrawList* draw = ImGui::GetWindowDrawList();

    draw->AddText(
        ImVec2(textPos.x + 2.0f, textPos.y + 2.0f),
        IM_COL32(0, 0, 0, 200),
        "Teleport Ring"
    );

    ImGui::TextColored(ImVec4(1.0f, 0.2f, 0.2f, 1.0f), "Teleport Ring");
    ImGui::SetWindowFontScale(1.0f);

    ImGui::Spacing();
    ImGui::Spacing();

    float windowWidth = ImGui::GetWindowWidth();
    float toggleHeight = ImGui::GetFrameHeight() * 1.35f;
    float toggleWidth = toggleHeight * 2.0f;
    float posX = (windowWidth - toggleWidth) * 0.5f;

    ImGui::SetCursorPosX(posX);
    ToggleSwitchFloat("##TeleportRingToggle", &TeleportRing);

    ImGui::Spacing();
    ImGui::SliderFloat("Y Offset", &TeleportRingYOffset, 0.0f, 10.0f, "%.1f");

    ImGui::End();

    ImGui::PopStyleVar();
}

if (WinFlyHack) {
    
    ImGui::SetNextWindowSize(ImVec2(150, 100), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowBgAlpha(0.0f);

    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);

    ImGui::Begin("##FlyHackOP", nullptr,
        ImGuiWindowFlags_NoTitleBar |
        ImGuiWindowFlags_NoCollapse |
        ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_AlwaysAutoResize |
        ImGuiWindowFlags_NoSavedSettings
    );

   
    ImGui::SetWindowFontScale(1.2f);
    
    ImVec2 textPos = ImGui::GetCursorScreenPos();
    ImDrawList* draw = ImGui::GetWindowDrawList();
    
   
    draw->AddText(
        ImVec2(textPos.x + 2.0f, textPos.y + 2.0f),
        IM_COL32(0, 0, 0, 200),
        "Fly Hack OP"
    );
    
    

ImGui::TextColored(ImVec4(0.0f, 1.0f, 0.5f, 1.0f), "Fly Hack OP");
    ImGui::SetWindowFontScale(1.0f);

   
    ImGui::Spacing();
    ImGui::Spacing(); 

    float windowWidth = ImGui::GetWindowWidth();
    float toggleHeight = ImGui::GetFrameHeight() * 1.35f;
    float toggleWidth = toggleHeight * 2.0f; 
    float posX = (windowWidth - toggleWidth) * 0.5f;
    
    ImGui::SetCursorPosX(posX);
    ToggleSwitchFloat("##FlyHackOPToggle", &FlyHackOP);

    ImGui::End();

    ImGui::PopStyleVar();
}

if (WinTPWall) {
    
    ImGui::SetNextWindowSize(ImVec2(150, 100), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowBgAlpha(0.0f);

    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);

    ImGui::Begin("##TPWall", nullptr,
        ImGuiWindowFlags_NoTitleBar |
        ImGuiWindowFlags_NoCollapse |
        ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_AlwaysAutoResize |
        ImGuiWindowFlags_NoSavedSettings
    );

   
    ImGui::SetWindowFontScale(1.2f);
    
    ImVec2 textPos = ImGui::GetCursorScreenPos();
    ImDrawList* draw = ImGui::GetWindowDrawList();
    
   
    draw->AddText(
        ImVec2(textPos.x + 2.0f, textPos.y + 2.0f),
        IM_COL32(0, 0, 0, 200),
        "TP Wall"
    );
    
    
    ImGui::TextColored(ImVec4(0.0f, 1.0f, 1.0f, 1.0f), "TP Wall");
    ImGui::SetWindowFontScale(1.0f);

   
    ImGui::Spacing();
    ImGui::Spacing(); 

    float windowWidth = ImGui::GetWindowWidth();
    float toggleHeight = ImGui::GetFrameHeight() * 1.35f;
    float toggleWidth = toggleHeight * 2.0f; 
    float posX = (windowWidth - toggleWidth) * 0.5f;
    
    ImGui::SetCursorPosX(posX);
    ToggleSwitchFloat("##TPwallToggle", &TPWall);

    ImGui::End();

    ImGui::PopStyleVar();
}

if (WinUnder) {
    
    ImGui::SetNextWindowSize(ImVec2(150, 100), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowBgAlpha(0.0f);

    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);

    ImGui::Begin("##UnderMap", nullptr,
        ImGuiWindowFlags_NoTitleBar |
        ImGuiWindowFlags_NoCollapse |
        ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_AlwaysAutoResize |
        ImGuiWindowFlags_NoSavedSettings
    );

   
    ImGui::SetWindowFontScale(1.2f);
    
    ImVec2 textPos = ImGui::GetCursorScreenPos();
    ImDrawList* draw = ImGui::GetWindowDrawList();
    
   
    draw->AddText(
        ImVec2(textPos.x + 2.0f, textPos.y + 2.0f),
        IM_COL32(0, 0, 0, 200),
        "Under Map"
    );
    
    
    ImGui::TextColored(ImVec4(0.60f, 0.20f, 1.00f, 1.00f), "Under Map"); // أرجواني
    ImGui::SetWindowFontScale(1.0f);

   
    ImGui::Spacing();
    ImGui::Spacing(); 

    float windowWidth = ImGui::GetWindowWidth();
    float toggleHeight = ImGui::GetFrameHeight() * 1.35f;
    float toggleWidth = toggleHeight * 2.0f; 
    float posX = (windowWidth - toggleWidth) * 0.5f;
    
    ImGui::SetCursorPosX(posX);
    ToggleSwitchFloat("##UnderToggle", &Underground);

    ImGui::End();

    ImGui::PopStyleVar();
    
}

if (WinNoClip) {
    ImGui::SetNextWindowSize(ImVec2(150, 120), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowBgAlpha(0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);

    ImGui::Begin("##NoClip", nullptr,
        ImGuiWindowFlags_NoTitleBar |
        ImGuiWindowFlags_NoCollapse |
        ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_AlwaysAutoResize |
        ImGuiWindowFlags_NoSavedSettings
    );

    ImGui::SetWindowFontScale(1.2f);
    ImVec2 textPos = ImGui::GetCursorScreenPos();
    ImDrawList* draw = ImGui::GetWindowDrawList();
    draw->AddText(ImVec2(textPos.x + 2.0f, textPos.y + 2.0f), IM_COL32(0, 0, 0, 200), "No Clip");
    ImGui::TextColored(ImVec4(0.0f, 1.0f, 1.0f, 1.0f), "No Clip");
    ImGui::SetWindowFontScale(1.0f);

    ImGui::Spacing();
    float windowWidth = ImGui::GetWindowWidth();
    float toggleHeight = ImGui::GetFrameHeight() * 1.35f;
    float toggleWidth = toggleHeight * 2.0f;
    float posX = (windowWidth - toggleWidth) * 0.5f;
    ImGui::SetCursorPosX(posX);
    ToggleSwitchFloat("##NoClipToggle", &NoClipActive);

    ImGui::End();
    ImGui::PopStyleVar();
}

if (WinFlipPlayer) {
    ImGui::SetNextWindowSize(ImVec2(150, 100), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowBgAlpha(0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);

    ImGui::Begin("##FlipPlayer", nullptr,
        ImGuiWindowFlags_NoTitleBar |
        ImGuiWindowFlags_NoCollapse |
        ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_AlwaysAutoResize |
        ImGuiWindowFlags_NoSavedSettings
    );

    ImGui::SetWindowFontScale(1.2f);
    ImVec2 textPos = ImGui::GetCursorScreenPos();
    ImDrawList* draw = ImGui::GetWindowDrawList();
    draw->AddText(ImVec2(textPos.x + 2.0f, textPos.y + 2.0f), IM_COL32(0, 0, 0, 200), "Flip Enemy");
    ImGui::TextColored(ImVec4(1.0f, 0.6f, 0.1f, 1.0f), "Flip Enemy");
    ImGui::SetWindowFontScale(1.0f);

    ImGui::Spacing();
    float windowWidth = ImGui::GetWindowWidth();
    float toggleHeight = ImGui::GetFrameHeight() * 1.35f;
    float toggleWidth = toggleHeight * 2.0f;
    float posX = (windowWidth - toggleWidth) * 0.5f;
    ImGui::SetCursorPosX(posX);
    ToggleSwitchFloat("##FlipPlayerToggle", &FlipPlayerActive);

    ImGui::End();
    ImGui::PopStyleVar();
}

if (WinTele) {
    
    ImGui::SetNextWindowSize(ImVec2(150, 100), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowBgAlpha(0.0f);

    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);

    ImGui::Begin("##Teleport", nullptr,
        ImGuiWindowFlags_NoTitleBar |
        ImGuiWindowFlags_NoCollapse |
        ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_AlwaysAutoResize |
        ImGuiWindowFlags_NoSavedSettings
    );

   
    ImGui::SetWindowFontScale(1.2f);
    
    ImVec2 textPos = ImGui::GetCursorScreenPos();
    ImDrawList* draw = ImGui::GetWindowDrawList();
    
   
    draw->AddText(
        ImVec2(textPos.x + 2.0f, textPos.y + 2.0f),
        IM_COL32(0, 0, 0, 200),
        "Teleport"
    );
    
    
    ImGui::TextColored(ImVec4(1.0f, 0.0f, 0.0f, 1.0f), "Teleport");
    ImGui::SetWindowFontScale(1.0f);

   
    ImGui::Spacing();
    ImGui::Spacing(); 

    float windowWidth = ImGui::GetWindowWidth();
    float toggleHeight = ImGui::GetFrameHeight() * 1.35f;
    float toggleWidth = toggleHeight * 2.0f; 
    float posX = (windowWidth - toggleWidth) * 0.5f;
    
    ImGui::SetCursorPosX(posX);
    ToggleSwitchFloat("##TeleportToggle", &Teleport);

    ImGui::End();

    ImGui::PopStyleVar();
    
if (Teleport)
{
    float offTime = -1.0f;

    switch (TeleportOffTimer)
    {
        case 1:
            offTime = 0.5f;
            break;

        case 2:
            offTime = 1.2f;
            break;
    }

    if (offTime >= 0.0f &&
        (ImGui::GetTime() - TeleportTime) >= offTime)
    {
        Teleport = false;
    }
}
    
}

if (WinEnable) {
    
    ImGui::SetNextWindowSize(ImVec2(150, 100), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowBgAlpha(0.0f);

    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);

    ImGui::Begin("##EnableFuncs", nullptr,
        ImGuiWindowFlags_NoTitleBar |
        ImGuiWindowFlags_NoCollapse |
        ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_AlwaysAutoResize |
        ImGuiWindowFlags_NoSavedSettings
    );

   
    ImGui::SetWindowFontScale(1.2f);
    
    ImVec2 textPos = ImGui::GetCursorScreenPos();
    ImDrawList* draw = ImGui::GetWindowDrawList();
    
   
    draw->AddText(
        ImVec2(textPos.x + 2.0f, textPos.y + 2.0f),
        IM_COL32(0, 0, 0, 200),
        "Enable All"
    );
    
    
    ImGui::TextColored(ImVec4(1.00f, 0.00f, 0.00f, 1.00f), "Enable All");
    ImGui::SetWindowFontScale(1.0f);

   
    ImGui::Spacing();
    ImGui::Spacing(); 

    float windowWidth = ImGui::GetWindowWidth();
    float toggleHeight = ImGui::GetFrameHeight() * 1.35f;
    float toggleWidth = toggleHeight * 2.0f; 
    float posX = (windowWidth - toggleWidth) * 0.5f;
    
    ImGui::SetCursorPosX(posX);
    ToggleSwitchFloat("##EnableFuncsToggle", &Enable);

    ImGui::End();

    ImGui::PopStyleVar();
        
}


if (WinMark) {
    
    ImGui::SetNextWindowSize(ImVec2(150, 100), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowBgAlpha(0.0f);

    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);

    ImGui::Begin("##TeleMark", nullptr,
        ImGuiWindowFlags_NoTitleBar |
        ImGuiWindowFlags_NoCollapse |
        ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_AlwaysAutoResize |
        ImGuiWindowFlags_NoSavedSettings
    );

   
    ImGui::SetWindowFontScale(1.2f);
    
    ImVec2 textPos = ImGui::GetCursorScreenPos();
    ImDrawList* draw = ImGui::GetWindowDrawList();
    
   
    draw->AddText(
        ImVec2(textPos.x + 2.0f, textPos.y + 2.0f),
        IM_COL32(0, 0, 0, 200),
        "Teleport Mark"
    );
    
    
    ImGui::TextColored(ImVec4(1.0f, 0.0f, 0.0f, 1.0f), "Teleport Mark");
    ImGui::SetWindowFontScale(1.0f);

   
    ImGui::Spacing();
    ImGui::Spacing(); 

    float windowWidth = ImGui::GetWindowWidth();
    float toggleHeight = ImGui::GetFrameHeight() * 1.35f;
    float toggleWidth = toggleHeight * 2.0f; 
    float posX = (windowWidth - toggleWidth) * 0.5f;
    
    ImGui::SetCursorPosX(posX);
    ToggleSwitchFloat("##TeleMarkToggle", &TeleMark);

    ImGui::End();

    ImGui::PopStyleVar();
    
if (TeleMark)
{
    float offTime = -1.0f;

    switch (TeleportOffTimer)
    {
        case 1:
            offTime = 0.5f;
            break;

        case 2:
            offTime = 1.2f;
            break;
    }

    if (offTime >= 0.0f &&
        (ImGui::GetTime() - TeleportTime) >= offTime)
    {
        TeleMark = false;
    }
}
    
}

    ImGui::Render();
    
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        return old_eglSwapBuffers(dpy, surface);
}


typedef unsigned long DWORD;
 static uintptr_t libBase;



inline void StartGUI() {
    void *ptr_eglSwapBuffer = DobbySymbolResolver("/system/lib/libEGL.so", "eglSwapBuffers");
    if (ptr_eglSwapBuffer != nullptr) {
        DobbyHook((void *)ptr_eglSwapBuffer, (void *)hook_eglSwapBuffers, (void **)&old_eglSwapBuffers);
        LOGD("GUI started successfully");
    }
}


void hack_thread(pid_t pid) {
    LOGD("Hack Thread initiated for PID: %i", pid);

    for (int i = 0; i < 10; i++) {
        il2cpp_base = get_module_base(pid, "libil2cpp.so");
        if (il2cpp_base != 0) break;
        sleep(9);
    }

    if (il2cpp_base == 0) {
        LOGE("libil2cpp.so not found in thread %d", pid);
        std::terminate();
    }

    LOGD("IL2CPP base address: 0x%" PRIxPTR, il2cpp_base);
	sleep(9);




    Il2CppAttach();
    
    // Libunity Atach
    
//        do {
//        unity_base = get_module_base(pid, "libunity.so");
//        sleep(1);
//    } while (!unity_base);


//    InitPatches();

        // FIX TOUCH HOOK
        if (Class_Input__GetTouch) {
        DobbyHook(
            (void *)Class_Input__GetTouch,
            (void *)hook_GetTouch,
            (void **)&old_GetTouch
            );
        }
        
        
        // CHAMS CONFIG
        void* glesHandle = nullptr;

    while (!glesHandle) {
    glesHandle = dlopen("libGLESv2.so", RTLD_LAZY);
    sleep(1);
    }

    handle = glesHandle;

    static bool chamsInit = false;

    if (!chamsInit && mlovinit()) {
    LogShaders();
    WallhackChams();
    chamsInit = true;
    }

    InitAllHooks();
    InitSilentAim();
    StartGUI();
    

    
    while (true)
    {
        // GAME LOGIC
        UpdateSpeedhack();
        AutoSwitchLoop();

        if (AspectHack)
            UpdateAspect();

        if (FPS)
            UnlockFps();
            

        usleep(14000);
    }
}

void hack() {
     LOGD("Inject Ok");
    std::thread thread_hack(hack_thread, getpid());
    thread_hack.detach();
    
}









REGISTER_ZYGISK_MODULE(MyModule)