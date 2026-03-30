#include "main.h"
#include "./Game/SDK/SDK/CoreUObject_structs.hpp"
#include "./Game/SDK/SDK/Marvel_classes.hpp"
#include "./Game/Custom/Custom.h"
#include "global.h"
using namespace SDK;

#include "./Game/Cache/Cache.h"
#include "./Game/Hooks/DrawTransition.h"
#include <thread>
#include "ThirdParty/nlohmann/json.hpp"
using json = nlohmann::json;

#include <windows.h>
#include <commdlg.h>
#include <filesystem>
#include <vector>
#include <utility>
namespace fs = std::filesystem;
int countnum = -1;
bool sex = false;

typedef HRESULT(APIENTRY* Present12)(IDXGISwapChain* pSwapChain, UINT SyncInterval, UINT Flags);
Present12 oPresent = NULL;

typedef void(APIENTRY* DrawInstanced)(ID3D12GraphicsCommandList* dCommandList, UINT VertexCountPerInstance, UINT InstanceCount, UINT StartVertexLocation, UINT StartInstanceLocation);
DrawInstanced oDrawInstanced = NULL;

typedef void(APIENTRY* DrawIndexedInstanced)(ID3D12GraphicsCommandList* dCommandList, UINT IndexCountPerInstance, UINT InstanceCount, UINT StartIndexLocation, INT BaseVertexLocation, UINT StartInstanceLocation);
DrawIndexedInstanced oDrawIndexedInstanced = NULL;

typedef void(APIENTRY* ExecuteCommandLists)(ID3D12CommandQueue* queue, UINT NumCommandLists, ID3D12CommandList* ppCommandLists);
ExecuteCommandLists oExecuteCommandLists = NULL;

bool ShowMenu = false;  // Menu hidden by default, press Insert to show
bool ImGui_Initialised = false;

static std::string statusMessage = "";
static float messageTimer = 0.0f;
const float MESSAGE_DURATION = 2.0f;
static bool showHeroOverwritePopup = false;
static std::string pendingHeroName = "";
DWORD WINAPI SleepThread(LPVOID lpParam) {
    int seconds = *(int*)lpParam;
    Sleep(seconds * 1000);
    return 0;
}

namespace Process {
    DWORD ID;
    HANDLE Handle;
    HWND Hwnd;
    HMODULE Module;
    WNDPROC WndProc;
    int WindowWidth;
    int WindowHeight;
    LPCSTR Title;
    LPCSTR ClassName;
    LPCSTR Path;
}


DWORD WINAPI CreateConsole(LPVOID lpParameter)
{
    if (!AllocConsole()) {
        return 1;
    }

    FILE* fDummy;
    freopen_s(&fDummy, "CONOUT$", "w", stdout);
    freopen_s(&fDummy, "CONOUT$", "w", stderr);
    freopen_s(&fDummy, "CONIN$", "r", stdin);
    std::cout.clear();
    std::clog.clear();
    std::cerr.clear();
    std::cin.clear();

    HANDLE hConOut = CreateFile(("CONOUT$"), GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    HANDLE hConIn = CreateFile(("CONIN$"), GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    SetStdHandle(STD_OUTPUT_HANDLE, hConOut);
    SetStdHandle(STD_ERROR_HANDLE, hConOut);
    SetStdHandle(STD_INPUT_HANDLE, hConIn);
    std::wcout.clear();
    std::wclog.clear();
    std::wcerr.clear();
    std::wcin.clear();
    return 0;
}

namespace DirectX12Interface {
    ID3D12Device* Device = nullptr;
    ID3D12DescriptorHeap* DescriptorHeapBackBuffers = nullptr;
    ID3D12DescriptorHeap* DescriptorHeapImGuiRender = nullptr;
    ID3D12DescriptorHeap* DescriptorHeapSRV = nullptr;  // AMD compatibility: separate SRV heap
    ID3D12GraphicsCommandList* CommandList = nullptr;
    ID3D12CommandQueue* CommandQueue = nullptr;
    ID3D12Fence* Fence = nullptr;
    HANDLE FenceEvent = nullptr;

    struct _FrameContext {
        ID3D12CommandAllocator* CommandAllocator = nullptr;
        ID3D12Resource* Resource = nullptr;
        D3D12_CPU_DESCRIPTOR_HANDLE DescriptorHandle;
        UINT64 FenceValue = 0;
    };

    uintx_t BuffersCounts = -1;
    _FrameContext* FrameContext = nullptr;
    UINT64 FrameFenceCounter = 0;

    // Error recovery state
    bool IsInitialized = false;
    bool HasErrors = false;
}

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
LRESULT APIENTRY WndProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    if (ShowMenu) {
        ImGui_ImplWin32_WndProcHandler(hwnd, uMsg, wParam, lParam);
        return true;
    }
    return CallWindowProc(Process::WndProc, hwnd, uMsg, wParam, lParam);
}



std::string GetKeyName(int key) {
    char keyName[256] = "";
    UINT scanCode = MapVirtualKey(key, MAPVK_VK_TO_VSC);
    GetKeyNameTextA(scanCode << 16, keyName, sizeof(keyName));
    if (keyName[0] != '\0') {
        return std::string(keyName);
    }
    else {
        switch (key) {
        case VK_LBUTTON: return "LMB";
        case VK_RBUTTON: return "RMB";
        case VK_MBUTTON: return "MMB";
        default: return "Key " + std::to_string(key);
        }
    }
}



std::vector<std::string> MenuTitleList = { "AimBot", "Visual", "Misc", "Config" };
std::vector<std::string> VisualTitleList = { "ESP", "Color", "Builder" };
std::vector<std::string> MiscTitleList = { "Weapons", "Player", "Vehicles" };



static void CreateModernStyle()
{
    ImGuiStyle& style = ImGui::GetStyle();

    // Some overall scaling to ensure the style is more comfortable on high DPI displays.
    style.ScaleAllSizes(1.0f);

    // Window
    style.WindowPadding = ImVec2(10, 10);
    style.WindowRounding = 12.0f;  // Rounded corners
    style.WindowBorderSize = 1.5f;   // Thicker border
    style.WindowTitleAlign = ImVec2(0.5f, 0.5f);

    // Frame (generic widgets like checkboxes, sliders, etc.)
    style.FramePadding = ImVec2(8, 4);
    style.FrameRounding = 6.0f;
    style.FrameBorderSize = 1.0f;

    // Popups
    style.PopupRounding = 8.f;
    style.PopupBorderSize = 1.f;

    // Columns
    style.CellPadding = ImVec2(5, 5);

    // Grab (sliders, scrollbars)
    style.GrabRounding = 4.0f;
    style.GrabMinSize = 15.0f;

    // Tabs
    style.TabRounding = 6.0f;
    style.TabBorderSize = 1.0f;
    style.TouchExtraPadding = ImVec2(5.f, 5.f);

    ImVec4* colors = style.Colors;

    // A base "dark purple + dark grey" palette. 
    colors[ImGuiCol_WindowBg] = ImVec4(0.10f, 0.10f, 0.13f, 1.00f);
    colors[ImGuiCol_ChildBg] = ImVec4(0.12f, 0.12f, 0.15f, 1.00f);
    colors[ImGuiCol_Border] = ImVec4(0.25f, 0.25f, 0.35f, 0.55f);
    colors[ImGuiCol_FrameBg] = ImVec4(0.16f, 0.16f, 0.22f, 1.00f);
    colors[ImGuiCol_FrameBgHovered] = ImVec4(0.22f, 0.22f, 0.33f, 1.00f);
    colors[ImGuiCol_FrameBgActive] = ImVec4(0.26f, 0.26f, 0.36f, 1.00f);
    colors[ImGuiCol_TitleBg] = ImVec4(0.11f, 0.10f, 0.18f, 1.00f);
    colors[ImGuiCol_TitleBgActive] = ImVec4(0.25f, 0.18f, 0.38f, 1.00f);
    colors[ImGuiCol_TitleBgCollapsed] = ImVec4(0.05f, 0.05f, 0.08f, 1.00f);
    colors[ImGuiCol_MenuBarBg] = ImVec4(0.15f, 0.15f, 0.20f, 1.00f);
    colors[ImGuiCol_ScrollbarBg] = ImVec4(0.11f, 0.11f, 0.15f, 1.00f);
    colors[ImGuiCol_ScrollbarGrab] = ImVec4(0.30f, 0.30f, 0.43f, 0.55f);
    colors[ImGuiCol_ScrollbarGrabHovered] = ImVec4(0.35f, 0.35f, 0.50f, 0.65f);
    colors[ImGuiCol_ScrollbarGrabActive] = ImVec4(0.40f, 0.40f, 0.60f, 0.75f);
    colors[ImGuiCol_CheckMark] = ImVec4(0.74f, 0.64f, 1.00f, 1.00f);
    colors[ImGuiCol_SliderGrab] = ImVec4(0.54f, 0.44f, 0.90f, 1.00f);
    colors[ImGuiCol_SliderGrabActive] = ImVec4(0.64f, 0.54f, 0.95f, 1.00f);
    colors[ImGuiCol_Button] = ImVec4(0.28f, 0.22f, 0.48f, 1.00f);
    colors[ImGuiCol_ButtonHovered] = ImVec4(0.35f, 0.28f, 0.60f, 1.00f);
    colors[ImGuiCol_ButtonActive] = ImVec4(0.44f, 0.36f, 0.72f, 1.00f);
    colors[ImGuiCol_Header] = ImVec4(0.30f, 0.22f, 0.45f, 1.00f);
    colors[ImGuiCol_HeaderHovered] = ImVec4(0.40f, 0.28f, 0.55f, 1.00f);
    colors[ImGuiCol_HeaderActive] = ImVec4(0.45f, 0.35f, 0.65f, 1.00f);
    colors[ImGuiCol_Separator] = ImVec4(0.30f, 0.30f, 0.40f, 1.00f);
    colors[ImGuiCol_SeparatorHovered] = ImVec4(0.45f, 0.45f, 0.60f, 1.00f);
    colors[ImGuiCol_SeparatorActive] = ImVec4(0.50f, 0.50f, 0.70f, 1.00f);
    colors[ImGuiCol_ResizeGrip] = ImVec4(0.40f, 0.35f, 0.50f, 1.00f);
    colors[ImGuiCol_ResizeGripHovered] = ImVec4(0.50f, 0.45f, 0.60f, 1.00f);
    colors[ImGuiCol_ResizeGripActive] = ImVec4(0.60f, 0.55f, 0.70f, 1.00f);
    colors[ImGuiCol_Tab] = ImVec4(0.24f, 0.18f, 0.35f, 1.00f);
    colors[ImGuiCol_TabHovered] = ImVec4(0.34f, 0.26f, 0.46f, 1.00f);
    colors[ImGuiCol_TabActive] = ImVec4(0.40f, 0.30f, 0.55f, 1.00f);
    colors[ImGuiCol_TabUnfocused] = ImVec4(0.13f, 0.10f, 0.20f, 1.00f);
    colors[ImGuiCol_TabUnfocusedActive] = ImVec4(0.28f, 0.20f, 0.40f, 1.00f);


    // Text
    colors[ImGuiCol_Text] = ImVec4(0.90f, 0.90f, 0.95f, 1.00f);
    colors[ImGuiCol_TextDisabled] = ImVec4(0.50f, 0.50f, 0.55f, 1.00f);
    colors[ImGuiCol_TextSelectedBg] = ImVec4(0.46f, 0.32f, 0.66f, 0.50f);

    // We can keep on adjusting as we like...
}
void menu() {
    CreateModernStyle();

    static int selectedNav = 0;

    ImGui::SetNextWindowPos(ImVec2(15.0f, 15.0f), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(900.0f, 620.0f), ImGuiCond_FirstUseEver);

    if (ImGui::Begin("##ModMenu", nullptr, ImGuiWindowFlags_NoCollapse)) {
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0, 0));

        // Top header bar
        ImDrawList* drawList = ImGui::GetWindowDrawList();
        ImVec2 headerMin = ImGui::GetCursorScreenPos();
        ImVec2 headerMax = ImVec2(headerMin.x + ImGui::GetContentRegionAvail().x, headerMin.y + 45);
        drawList->AddRectFilled(headerMin, headerMax, ImGui::GetColorU32(ImVec4(0.08f, 0.08f, 0.12f, 1.0f)));
        drawList->AddLine(ImVec2(headerMin.x, headerMax.y), ImVec2(headerMax.x, headerMax.y), ImGui::GetColorU32(ImVec4(0.3f, 0.1f, 0.6f, 0.8f)), 2.0f);

        ImGui::SetCursorScreenPos(ImVec2(headerMin.x + 15, headerMin.y + 12));
        ImGui::TextUnformatted("NEXUS");
        ImGui::SameLine(ImGui::GetContentRegionMax().x - 40);
        ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1.0f), "v1.0");

        ImGui::PopStyleVar();
        ImGui::Spacing();
        ImGui::Spacing();

        // Main content with sidebar
        ImGui::BeginChild("Sidebar", ImVec2(120.0f, 0), true);
        {
            const char* navItems[] = { "AIMBOT", "VISUAL", "MISC", "CONFIG" };
            for (int i = 0; i < 4; i++) {
                ImGui::PushID(i);
                bool isSelected = (selectedNav == i);

                if (isSelected) {
                    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.3f, 0.1f, 0.6f, 1.0f));
                    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.4f, 0.15f, 0.7f, 1.0f));
                } else {
                    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.15f, 0.15f, 0.2f, 0.8f));
                    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.2f, 0.2f, 0.25f, 1.0f));
                }

                if (ImGui::Button(navItems[i], ImVec2(-1, 35))) {
                    selectedNav = i;
                }
                ImGui::PopStyleColor(2);
                ImGui::PopID();
                ImGui::Spacing();
            }
        }
        ImGui::EndChild();

        ImGui::SameLine();

        // Content area with scrolling
        ImGui::BeginChild("Content", ImVec2(0, 0), true);
        {
            ImGui::Spacing();

            switch (selectedNav) {
                case 0: { // AIMBOT
                    ImGui::Text("AIMBOT SYSTEM");
                    ImGui::Separator();
                    ImGui::Spacing();

                    ImGui::Text("Enable Aimbot");
                    ImGui::Checkbox("Enable##aimbot", &mods::aimbot);
                    ImGui::SliderFloat("Smoothing", &mods::smoothing, 1.0f, 200.0f, "%.1f");
                    int fovVal = (int)mods::fov;
                    if (ImGui::SliderInt("FOV", &fovVal, 10, 500)) mods::fov = (float)fovVal;
                    ImGui::SliderFloat("Max Distance", &mods::aimbotMaxDistance, 100.0f, 10000.0f, "%.0f");

                    ImGui::Spacing();
                    ImGui::Separator();
                    ImGui::Spacing();
                    ImGui::Text("Targeting");

                    const char* hitboxes[] = { "Head", "Neck", "Chest", "Pelvis", "Left Hand", "Right Hand" };
                    static int hitboxIdx = 0;
                    if (mods::aimHitbox == "Head") hitboxIdx = 0;
                    else if (mods::aimHitbox == "Neck") hitboxIdx = 1;
                    else if (mods::aimHitbox == "Chest") hitboxIdx = 2;
                    else if (mods::aimHitbox == "Pelvis") hitboxIdx = 3;
                    else if (mods::aimHitbox == "Left Hand") hitboxIdx = 4;
                    else if (mods::aimHitbox == "Right Hand") hitboxIdx = 5;
                    if (ImGui::Combo("Hitbox", &hitboxIdx, hitboxes, IM_ARRAYSIZE(hitboxes))) {
                        mods::aimHitbox = hitboxes[hitboxIdx];
                    }

                    static int priorityIdx = (int)mods::aimbotPriority;
                    const char* priorities[] = { "Least HP", "Most in FoV", "Least Distance" };
                    if (ImGui::Combo("Priority", &priorityIdx, priorities, IM_ARRAYSIZE(priorities))) {
                        mods::aimbotPriority = (mods::TargetingPriority)priorityIdx;
                    }

                    ImGui::Spacing();
                    ImGui::Separator();
                    ImGui::Spacing();
                    ImGui::Text("Advanced");

                    ImGui::Checkbox("Prediction", &mods::bAimPrediction);
                    if (mods::bAimPrediction) {
                        ImGui::SliderFloat("Projectile Speed", &mods::projectileSpeed, 1000.0f, 20000.0f, "%.0f");
                    }
                    ImGui::Checkbox("Humanizer", &mods::bAimHumanizer);
                    if (mods::bAimHumanizer) {
                        ImGui::SliderFloat("Humanizer Level", &mods::humanizerLevel, 0.0f, 30.0f, "%.1f");
                    }
                    ImGui::SliderFloat("Offset", &mods::aimOffset, -100.0f, 100.0f, "%.1f");

                    ImGui::Spacing();
                    ImGui::Separator();
                    ImGui::Spacing();
                    ImGui::Text("Filters");

                    ImGui::Checkbox("Team Check", &mods::bAimbotTeamCheck);
                    ImGui::Checkbox("Visible Check", &mods::VisCheck);
                    ImGui::Checkbox("Dynamic FOV", &mods::bDynamicFOV);

                    ImGui::Spacing();
                    ImGui::Separator();
                    ImGui::Spacing();
                    ImGui::Text("Visuals");

                    ImGui::Checkbox("FOV Circle", &mods::aimbotFovCircle);
                    ImGui::Checkbox("Snap Line", &mods::bAimbotSnapLine);
                    if (mods::bAimbotSnapLine) {
                        ImGui::ColorEdit3("Snap Color", (float*)&mods::snapLineColor);
                        ImGui::SliderFloat("Thickness", &mods::snapLineThickness, 1.0f, 5.0f);
                    }
                    break;
                }

                case 1: { // VISUAL
                    ImGui::Text("VISUAL ENGINE");
                    ImGui::Separator();
                    ImGui::Spacing();

                    ImGui::Text("ESP");
                    ImGui::Checkbox("Box", &mods::bESPBox);
                    ImGui::Checkbox("Health Bar", &mods::bHealthBar);
                    ImGui::Checkbox("Skeleton", &mods::bSkeletonESP);
                    ImGui::Checkbox("Tracers", &mods::bTracerLines);
                    ImGui::Checkbox("Glow", &mods::bGlow);
                    ImGui::Checkbox("Distance", &mods::bShowDistance);
                    ImGui::Checkbox("Names", &mods::bShowHeroNames);
                    ImGui::Checkbox("Health Text", &mods::bShowHealthText);
                    ImGui::Checkbox("Ultimate %", &mods::bUltimatePercentage);

                    ImGui::Spacing();
                    ImGui::Separator();
                    ImGui::Spacing();
                    ImGui::Text("Settings");

                    ImGui::SliderFloat("Max Distance##esp", &mods::espMaxDistance, 10.0f, 500.0f, "%.1f");
                    ImGui::SliderFloat("Text Scale", &mods::textScale, 0.5f, 2.0f, "%.1f");

                    static int boxTypeIdx = (int)mods::espBoxType;
                    const char* boxTypes[] = { "2D", "3D", "Cornered" };
                    if (ImGui::Combo("Box Type", &boxTypeIdx, boxTypes, IM_ARRAYSIZE(boxTypes))) {
                        mods::espBoxType = (mods::ESPBoxType)boxTypeIdx;
                    }

                    ImGui::Spacing();
                    ImGui::Separator();
                    ImGui::Spacing();
                    ImGui::Text("Colors");

                    ImGui::ColorEdit3("Visible", (float*)&mods::visibleColor);
                    ImGui::ColorEdit3("Hidden", (float*)&mods::nonVisibleColor);
                    ImGui::ColorEdit3("Skeleton", (float*)&mods::skeletonESPColor);
                    ImGui::ColorEdit3("Tracer", (float*)&mods::tracerColor);
                    break;
                }

                case 2: { // MISC
                    ImGui::Text("MISC FEATURES");
                    ImGui::Separator();
                    ImGui::Spacing();

                    ImGui::Text("Weapons");
                    ImGui::Checkbox("Rapid Fire", &mods::bRapidFire);
                    if (mods::bRapidFire) {
                        ImGui::SliderFloat("Rate", &mods::rapidFireRate, 0.01f, 2.0f, "%.2f");
                    }
                    ImGui::Checkbox("Trigger Bot", &mods::TriggerBot);
                    if (mods::TriggerBot) {
                        ImGui::SliderFloat("Distance##trigger", &mods::TriggerBotDistance, 100.0f, 10000.0f, "%.0f");
                    }

                    ImGui::Spacing();
                    ImGui::Separator();
                    ImGui::Spacing();
                    ImGui::Text("Player");

                    ImGui::Checkbox("Spinbot", &mods::bSpinbot);
                    if (mods::bSpinbot) {
                        ImGui::SliderFloat("Speed X", &mods::SpiningSpeedX, 1.0f, 50.f, "%.2f");
                        ImGui::SliderFloat("Speed Y", &mods::SpiningSpeedY, 1.0f, 50.f, "%.2f");
                        ImGui::SliderFloat("Speed Z", &mods::SpiningSpeedZ, 1.0f, 50.f, "%.2f");
                        ImGui::Checkbox("Axis X", &mods::bSpinbotX);
                        ImGui::SameLine();
                        ImGui::Checkbox("Axis Y", &mods::bSpinbotY);
                        ImGui::SameLine();
                        ImGui::Checkbox("Axis Z", &mods::bSpinbotZ);
                    }
                    ImGui::Checkbox("Hide Player", &mods::Experimental::HideLocalPlayer);
                    ImGui::Checkbox("Small Player", &mods::Experimental::SmallPerson);
                    if (mods::Experimental::SmallPerson) {
                        ImGui::SliderFloat("Scale", &mods::Experimental::SmallPersonScale, 0.1f, 5.0f, "%.1f");
                    }

                    ImGui::Spacing();
                    ImGui::Separator();
                    ImGui::Spacing();
                    ImGui::Text("Vision");

                    ImGui::Checkbox("FOV Changer", &mods::fov_changer);
                    if (mods::fov_changer) {
                        int fovAmountVal = (int)mods::fov_changer_amount;
                        if (ImGui::SliderInt("FOV Amount", &fovAmountVal, 1, 200)) mods::fov_changer_amount = (float)fovAmountVal;
                    }
                    ImGui::Checkbox("Time Dilation", &mods::SelfCustomTimeDilationBool);
                    if (mods::SelfCustomTimeDilationBool) {
                        ImGui::SliderFloat("Dilation", &mods::SelfCustomTimeDilationFloat, 0.0f, 1.0f, "%.2f");
                    }
                    break;
                }

                case 3: { // CONFIG
                    ImGui::Text("CONFIGURATION");
                    ImGui::Separator();
                    ImGui::Spacing();

                    ImGui::Text("General");
                    ImGui::Checkbox("Local Check", &mods::LocalCheck);

                    ImGui::Spacing();
                    ImGui::Separator();
                    ImGui::Spacing();
                    ImGui::Text("Crosshair");

                    static int crosshairIdx = (int)mods::crosshairType;
                    const char* crosshairs[] = { "None", "Dot", "Cross", "Circle" };
                    if (ImGui::Combo("Type", &crosshairIdx, crosshairs, IM_ARRAYSIZE(crosshairs))) {
                        mods::crosshairType = (mods::CrosshairType)crosshairIdx;
                    }
                    ImGui::SliderFloat("Size##ch", &mods::crosshairSize, 1.0f, 50.0f, "%.1f");
                    ImGui::SliderFloat("Thickness##ch", &mods::crosshairThickness, 0.5f, 5.0f, "%.1f");
                    ImGui::ColorEdit4("Color##crosshair", (float*)&mods::crosshairColor);

                    ImGui::Spacing();
                    ImGui::Separator();
                    ImGui::Spacing();
                    ImGui::Text("Menu");

                    ImGui::Text("Toggle Key: %s", mods::menuToggleKeyName.c_str());
                    if (ImGui::Button("Bind Key", ImVec2(-1, 0))) mods::isSettingMenuKey = true;
                    if (mods::isSettingMenuKey) {
                        ImGui::TextColored(ImVec4(0.2f, 0.7f, 1.0f, 1.0f), "Press any key...");
                    }
                    break;
                }
            }
        }
        ImGui::EndChild();

        ImGui::End();
    }
}

HRESULT APIENTRY hkPresent(IDXGISwapChain3* pSwapChain, UINT SyncInterval, UINT Flags) {
    if (!pSwapChain) {
        printf("hkPresent: SwapChain is null\n");
        return E_POINTER;
    }

    HRESULT hr = S_OK;

    if (!ImGui_Initialised) {
        if (FAILED(pSwapChain->GetDevice(__uuidof(ID3D12Device), (void**)&DirectX12Interface::Device))) {
            printf("hkPresent: Failed to get device\n");
            DirectX12Interface::HasErrors = true;
            return oPresent(pSwapChain, SyncInterval, Flags);
        }
        if (!DirectX12Interface::Device) {
            printf("hkPresent: Device is null after GetDevice\n");
            DirectX12Interface::HasErrors = true;
            return E_FAIL;
        }

        // Create fence with event handle
        hr = DirectX12Interface::Device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&DirectX12Interface::Fence));
        if (FAILED(hr)) {
            printf("hkPresent: Failed to create fence, hr=0x%X\n", hr);
            DirectX12Interface::Device->Release();
            DirectX12Interface::Device = nullptr;
            DirectX12Interface::HasErrors = true;
            return oPresent(pSwapChain, SyncInterval, Flags);
        }

        // Create fence event for proper synchronization
        DirectX12Interface::FenceEvent = CreateEventEx(nullptr, FALSE, FALSE, EVENT_ALL_ACCESS);
        if (!DirectX12Interface::FenceEvent) {
            printf("hkPresent: Failed to create fence event\n");
            DirectX12Interface::Fence->Release();
            DirectX12Interface::Fence = nullptr;
            DirectX12Interface::Device->Release();
            DirectX12Interface::Device = nullptr;
            DirectX12Interface::HasErrors = true;
            return oPresent(pSwapChain, SyncInterval, Flags);
        }

        ImGui::CreateContext();
        ImGuiIO& io = ImGui::GetIO();
        io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
        io.ConfigWindowsMoveFromTitleBarOnly = true;  // Better compatibility
        io.IniFilename = nullptr;  // Disable INI file saving to avoid disk writes

        // Cross-platform configuration for maximum stability
        io.ConfigInputTextCursorBlink = true;           // Better UX
        io.ConfigDragClickToInputText = true;           // Better mouse interaction
        io.MouseDoubleClickTime = 0.30f;                // Standard double-click timing
        io.MouseDoubleClickMaxDist = 6.0f;              // Standard drag threshold

        // Performance settings for AMD compatibility
        io.ConfigMacOSXBehaviors = false;               // Windows behavior

        mods::fontNames.clear();
        mods::availableFonts.clear();

        // Font loading with fallback
        ImFont* defaultFont = io.Fonts->AddFontDefault();
        if (defaultFont) {
            mods::availableFonts.push_back(defaultFont);
            mods::fontNames.push_back("Default");
        }

        const char* fontPaths[] = { "tahoma.ttf", "arial.ttf", "cour.ttf", "verdana.ttf", "impact.ttf", "comic.ttf" };
        const char* fontNames[] = { "Tahoma", "Arial", "Courier New", "Verdana", "Impact", "Comic Sans MS" };

        for (int i = 0; i < 6; i++) {
            // Try Windows fonts directory (most common)
            std::string windowsFontPath = "C:\\Windows\\Fonts\\" + std::string(fontPaths[i]);
            ImFont* font = io.Fonts->AddFontFromFileTTF(windowsFontPath.c_str(), mods::baseFontSize);

            // If that fails, try system fonts alternative
            if (!font) {
                std::string altPath = "C:\\Windows\\System32\\..\\Fonts\\" + std::string(fontPaths[i]);
                font = io.Fonts->AddFontFromFileTTF(altPath.c_str(), mods::baseFontSize);
            }

            if (font) {
                mods::availableFonts.push_back(font);
                mods::fontNames.push_back(fontNames[i]);
            }
        }

        // Build font texture with error handling
        if (!io.Fonts->Build()) {
            printf("hkPresent: Failed to build font atlas\n");
            // Continue anyway - will use default font
        }

        DXGI_SWAP_CHAIN_DESC Desc;
        hr = pSwapChain->GetDesc(&Desc);
        if (FAILED(hr)) {
            printf("hkPresent: Failed to get swap chain desc, hr=0x%X\n", hr);
            DirectX12Interface::Fence->Release();
            DirectX12Interface::Fence = nullptr;
            CloseHandle(DirectX12Interface::FenceEvent);
            DirectX12Interface::FenceEvent = nullptr;
            DirectX12Interface::Device->Release();
            DirectX12Interface::Device = nullptr;
            DirectX12Interface::HasErrors = true;
            return oPresent(pSwapChain, SyncInterval, Flags);
        }

        Desc.Flags = DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH;
        Desc.OutputWindow = Process::Hwnd;
        Desc.Windowed = ((GetWindowLongPtr(Process::Hwnd, GWL_STYLE) & WS_POPUP) != 0) ? false : true;

        DirectX12Interface::BuffersCounts = Desc.BufferCount;

        // Validate buffer count (AMD sometimes behaves differently)
        if (DirectX12Interface::BuffersCounts == 0 || DirectX12Interface::BuffersCounts > 10) {
            printf("hkPresent: Invalid buffer count: %zu\n", DirectX12Interface::BuffersCounts);
            DirectX12Interface::Fence->Release();
            DirectX12Interface::Fence = nullptr;
            CloseHandle(DirectX12Interface::FenceEvent);
            DirectX12Interface::FenceEvent = nullptr;
            DirectX12Interface::Device->Release();
            DirectX12Interface::Device = nullptr;
            DirectX12Interface::HasErrors = true;
            return oPresent(pSwapChain, SyncInterval, Flags);
        }

        DirectX12Interface::FrameContext = new(std::nothrow) DirectX12Interface::_FrameContext[DirectX12Interface::BuffersCounts];
        if (!DirectX12Interface::FrameContext) {
            printf("hkPresent: Failed to allocate FrameContext\n");
            DirectX12Interface::Fence->Release();
            DirectX12Interface::Fence = nullptr;
            CloseHandle(DirectX12Interface::FenceEvent);
            DirectX12Interface::FenceEvent = nullptr;
            DirectX12Interface::Device->Release();
            DirectX12Interface::Device = nullptr;
            DirectX12Interface::HasErrors = true;
            return E_OUTOFMEMORY;
        }

        // AMD Compatibility: Separate descriptor heaps
        D3D12_DESCRIPTOR_HEAP_DESC DescriptorImGuiRender = {};
        DescriptorImGuiRender.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
        DescriptorImGuiRender.NumDescriptors = DirectX12Interface::BuffersCounts;
        DescriptorImGuiRender.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
        DescriptorImGuiRender.NodeMask = 0;

        hr = DirectX12Interface::Device->CreateDescriptorHeap(&DescriptorImGuiRender, IID_PPV_ARGS(&DirectX12Interface::DescriptorHeapImGuiRender));
        if (FAILED(hr)) {
            printf("hkPresent: Failed to create ImGui descriptor heap, hr=0x%X\n", hr);
            delete[] DirectX12Interface::FrameContext;
            DirectX12Interface::FrameContext = nullptr;
            DirectX12Interface::Fence->Release();
            DirectX12Interface::Fence = nullptr;
            CloseHandle(DirectX12Interface::FenceEvent);
            DirectX12Interface::FenceEvent = nullptr;
            DirectX12Interface::Device->Release();
            DirectX12Interface::Device = nullptr;
            DirectX12Interface::HasErrors = true;
            return oPresent(pSwapChain, SyncInterval, Flags);
        }

        // Create per-frame command allocators (CRITICAL for AMD)
        for (size_t i = 0; i < DirectX12Interface::BuffersCounts; i++) {
            hr = DirectX12Interface::Device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&DirectX12Interface::FrameContext[i].CommandAllocator));
            if (FAILED(hr)) {
                printf("hkPresent: Failed to create command allocator for frame %zu, hr=0x%X\n", i, hr);

                // Cleanup on failure
                for (size_t j = 0; j < i; j++) {
                    if (DirectX12Interface::FrameContext[j].CommandAllocator) {
                        DirectX12Interface::FrameContext[j].CommandAllocator->Release();
                        DirectX12Interface::FrameContext[j].CommandAllocator = nullptr;
                    }
                }
                delete[] DirectX12Interface::FrameContext;
                DirectX12Interface::FrameContext = nullptr;
                DirectX12Interface::DescriptorHeapImGuiRender->Release();
                DirectX12Interface::DescriptorHeapImGuiRender = nullptr;
                DirectX12Interface::Fence->Release();
                DirectX12Interface::Fence = nullptr;
                CloseHandle(DirectX12Interface::FenceEvent);
                DirectX12Interface::FenceEvent = nullptr;
                DirectX12Interface::Device->Release();
                DirectX12Interface::Device = nullptr;
                DirectX12Interface::HasErrors = true;
                return oPresent(pSwapChain, SyncInterval, Flags);
            }
        }

        hr = DirectX12Interface::Device->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, DirectX12Interface::FrameContext[0].CommandAllocator, NULL, IID_PPV_ARGS(&DirectX12Interface::CommandList));
        if (FAILED(hr) || FAILED(DirectX12Interface::CommandList->Close())) {
            printf("hkPresent: Failed to create or close command list, hr=0x%X\n", hr);

            for (size_t i = 0; i < DirectX12Interface::BuffersCounts; i++) {
                if (DirectX12Interface::FrameContext[i].CommandAllocator) {
                    DirectX12Interface::FrameContext[i].CommandAllocator->Release();
                    DirectX12Interface::FrameContext[i].CommandAllocator = nullptr;
                }
            }
            delete[] DirectX12Interface::FrameContext;
            DirectX12Interface::FrameContext = nullptr;
            DirectX12Interface::DescriptorHeapImGuiRender->Release();
            DirectX12Interface::DescriptorHeapImGuiRender = nullptr;
            DirectX12Interface::Fence->Release();
            DirectX12Interface::Fence = nullptr;
            CloseHandle(DirectX12Interface::FenceEvent);
            DirectX12Interface::FenceEvent = nullptr;
            DirectX12Interface::Device->Release();
            DirectX12Interface::Device = nullptr;
            DirectX12Interface::HasErrors = true;
            return oPresent(pSwapChain, SyncInterval, Flags);
        }

        D3D12_DESCRIPTOR_HEAP_DESC DescriptorBackBuffers = {};
        DescriptorBackBuffers.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
        DescriptorBackBuffers.NumDescriptors = DirectX12Interface::BuffersCounts;
        DescriptorBackBuffers.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_NONE;
        DescriptorBackBuffers.NodeMask = 0;

        hr = DirectX12Interface::Device->CreateDescriptorHeap(&DescriptorBackBuffers, IID_PPV_ARGS(&DirectX12Interface::DescriptorHeapBackBuffers));
        if (FAILED(hr)) {
            printf("hkPresent: Failed to create back buffers descriptor heap, hr=0x%X\n", hr);

            for (size_t i = 0; i < DirectX12Interface::BuffersCounts; i++) {
                if (DirectX12Interface::FrameContext[i].CommandAllocator) {
                    DirectX12Interface::FrameContext[i].CommandAllocator->Release();
                    DirectX12Interface::FrameContext[i].CommandAllocator = nullptr;
                }
            }
            DirectX12Interface::CommandList->Release();
            delete[] DirectX12Interface::FrameContext;
            DirectX12Interface::FrameContext = nullptr;
            DirectX12Interface::DescriptorHeapImGuiRender->Release();
            DirectX12Interface::DescriptorHeapImGuiRender = nullptr;
            DirectX12Interface::Fence->Release();
            DirectX12Interface::Fence = nullptr;
            CloseHandle(DirectX12Interface::FenceEvent);
            DirectX12Interface::FenceEvent = nullptr;
            DirectX12Interface::Device->Release();
            DirectX12Interface::Device = nullptr;
            DirectX12Interface::HasErrors = true;
            return oPresent(pSwapChain, SyncInterval, Flags);
        }

        const auto RTVDescriptorSize = DirectX12Interface::Device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);
        D3D12_CPU_DESCRIPTOR_HANDLE RTVHandle = DirectX12Interface::DescriptorHeapBackBuffers->GetCPUDescriptorHandleForHeapStart();

        for (size_t i = 0; i < DirectX12Interface::BuffersCounts; i++) {
            ID3D12Resource* pBackBuffer = nullptr;
            hr = pSwapChain->GetBuffer(i, IID_PPV_ARGS(&pBackBuffer));
            if (FAILED(hr)) {
                printf("hkPresent: Failed to get back buffer %zu, hr=0x%X\n", i, hr);

                for (size_t j = 0; j < i; j++) {
                    if (DirectX12Interface::FrameContext[j].Resource) {
                        DirectX12Interface::FrameContext[j].Resource->Release();
                        DirectX12Interface::FrameContext[j].Resource = nullptr;
                    }
                }

                DirectX12Interface::DescriptorHeapBackBuffers->Release();
                for (size_t j = 0; j < DirectX12Interface::BuffersCounts; j++) {
                    if (DirectX12Interface::FrameContext[j].CommandAllocator) {
                        DirectX12Interface::FrameContext[j].CommandAllocator->Release();
                        DirectX12Interface::FrameContext[j].CommandAllocator = nullptr;
                    }
                }
                DirectX12Interface::CommandList->Release();
                delete[] DirectX12Interface::FrameContext;
                DirectX12Interface::FrameContext = nullptr;
                DirectX12Interface::DescriptorHeapImGuiRender->Release();
                DirectX12Interface::DescriptorHeapImGuiRender = nullptr;
                DirectX12Interface::Fence->Release();
                DirectX12Interface::Fence = nullptr;
                CloseHandle(DirectX12Interface::FenceEvent);
                DirectX12Interface::FenceEvent = nullptr;
                DirectX12Interface::Device->Release();
                DirectX12Interface::Device = nullptr;
                DirectX12Interface::HasErrors = true;
                return oPresent(pSwapChain, SyncInterval, Flags);
            }
            DirectX12Interface::FrameContext[i].DescriptorHandle = RTVHandle;
            DirectX12Interface::Device->CreateRenderTargetView(pBackBuffer, nullptr, RTVHandle);
            DirectX12Interface::FrameContext[i].Resource = pBackBuffer;
            RTVHandle.ptr += RTVDescriptorSize;
        }

        if (!ImGui_ImplWin32_Init(Process::Hwnd)) {
            printf("hkPresent: Failed to initialize ImGui Win32\n");
            DirectX12Interface::HasErrors = true;
            // Cleanup
            for (size_t i = 0; i < DirectX12Interface::BuffersCounts; i++) {
                if (DirectX12Interface::FrameContext[i].Resource) {
                    DirectX12Interface::FrameContext[i].Resource->Release();
                    DirectX12Interface::FrameContext[i].Resource = nullptr;
                }
                if (DirectX12Interface::FrameContext[i].CommandAllocator) {
                    DirectX12Interface::FrameContext[i].CommandAllocator->Release();
                    DirectX12Interface::FrameContext[i].CommandAllocator = nullptr;
                }
            }
            DirectX12Interface::DescriptorHeapBackBuffers->Release();
            DirectX12Interface::CommandList->Release();
            delete[] DirectX12Interface::FrameContext;
            DirectX12Interface::FrameContext = nullptr;
            DirectX12Interface::DescriptorHeapImGuiRender->Release();
            DirectX12Interface::DescriptorHeapImGuiRender = nullptr;
            DirectX12Interface::Fence->Release();
            DirectX12Interface::Fence = nullptr;
            CloseHandle(DirectX12Interface::FenceEvent);
            DirectX12Interface::FenceEvent = nullptr;
            DirectX12Interface::Device->Release();
            DirectX12Interface::Device = nullptr;
            return oPresent(pSwapChain, SyncInterval, Flags);
        }

        if (!ImGui_ImplDX12_Init(DirectX12Interface::Device, DirectX12Interface::BuffersCounts, DXGI_FORMAT_R8G8B8A8_UNORM, DirectX12Interface::DescriptorHeapImGuiRender, DirectX12Interface::DescriptorHeapImGuiRender->GetCPUDescriptorHandleForHeapStart(), DirectX12Interface::DescriptorHeapImGuiRender->GetGPUDescriptorHandleForHeapStart())) {
            printf("hkPresent: Failed to initialize ImGui DX12\n");
            DirectX12Interface::HasErrors = true;
            ImGui_ImplWin32_Shutdown();

            // Cleanup
            for (size_t i = 0; i < DirectX12Interface::BuffersCounts; i++) {
                if (DirectX12Interface::FrameContext[i].Resource) {
                    DirectX12Interface::FrameContext[i].Resource->Release();
                    DirectX12Interface::FrameContext[i].Resource = nullptr;
                }
                if (DirectX12Interface::FrameContext[i].CommandAllocator) {
                    DirectX12Interface::FrameContext[i].CommandAllocator->Release();
                    DirectX12Interface::FrameContext[i].CommandAllocator = nullptr;
                }
            }
            DirectX12Interface::DescriptorHeapBackBuffers->Release();
            DirectX12Interface::CommandList->Release();
            delete[] DirectX12Interface::FrameContext;
            DirectX12Interface::FrameContext = nullptr;
            DirectX12Interface::DescriptorHeapImGuiRender->Release();
            DirectX12Interface::DescriptorHeapImGuiRender = nullptr;
            DirectX12Interface::Fence->Release();
            DirectX12Interface::Fence = nullptr;
            CloseHandle(DirectX12Interface::FenceEvent);
            DirectX12Interface::FenceEvent = nullptr;
            DirectX12Interface::Device->Release();
            DirectX12Interface::Device = nullptr;
            return oPresent(pSwapChain, SyncInterval, Flags);
        }

        ImGui_ImplDX12_CreateDeviceObjects();
        ImGui::GetIO().ImeWindowHandle = Process::Hwnd;
        Process::WndProc = (WNDPROC)SetWindowLongPtr(Process::Hwnd, GWLP_WNDPROC, (__int3264)(LONG_PTR)WndProc);

        DirectX12Interface::IsInitialized = true;
        ImGui_Initialised = true;
    }

    // Skip rendering if initialization failed
    if (DirectX12Interface::HasErrors || !DirectX12Interface::IsInitialized) {
        return oPresent(pSwapChain, SyncInterval, Flags);
    }

    if (!DirectX12Interface::CommandQueue) {
        printf("hkPresent: CommandQueue is null\n");
        return oPresent(pSwapChain, SyncInterval, Flags);
    }

    // AMD Compatibility: Proper synchronization
    UINT CurrentBackBufferIndex = pSwapChain->GetCurrentBackBufferIndex();
    DirectX12Interface::_FrameContext& CurrentFrameContext = DirectX12Interface::FrameContext[CurrentBackBufferIndex];

    // Wait for previous frame on this buffer to complete
    if (CurrentFrameContext.FenceValue > 0 && DirectX12Interface::Fence->GetCompletedValue() < CurrentFrameContext.FenceValue) {
        if (DirectX12Interface::FenceEvent) {
            hr = DirectX12Interface::Fence->SetEventOnCompletion(CurrentFrameContext.FenceValue, DirectX12Interface::FenceEvent);
            if (SUCCEEDED(hr)) {
                WaitForSingleObject(DirectX12Interface::FenceEvent, INFINITE);
            }
        }
    }

    if (GetAsyncKeyState(mods::menuToggleKey) & 1) ShowMenu = !ShowMenu;

    if (GetAsyncKeyState(mods::espHotkey) & 1) mods::esp = !mods::esp;
    if (GetAsyncKeyState(mods::glowHotkey) & 1) mods::bGlow = !mods::bGlow;
    if (GetAsyncKeyState(mods::bulletTPHotkey) & 1) mods::bulletTP = !mods::bulletTP;
    if (GetAsyncKeyState(mods::spinbotHotkey) & 1) mods::bSpinbot = !mods::bSpinbot;

    ImGui_ImplDX12_NewFrame();
    ImGui_ImplWin32_NewFrame();
    ImGui::NewFrame();
    ImGui::GetIO().MouseDrawCursor = ShowMenu;

    if (messageTimer > 0.0f) {
        messageTimer -= ImGui::GetIO().DeltaTime;
        if (messageTimer <= 0.0f) statusMessage = "";
    }

    if (mods::isSettingAimbotKey) {
        for (int i = 1; i < 256; i++) {
            if (GetAsyncKeyState(i) & 0x8000) {
                mods::aimbotKey = i;
                mods::aimbotKeyName = GetKeyName(i);
                mods::isSettingAimbotKey = false;
                break;
            }
        }
    }

    if (mods::isSettingMenuKey) {
        for (int i = 1; i < 256; i++) {
            if (GetAsyncKeyState(i) & 0x8000) {
                mods::menuToggleKey = i;
                mods::menuToggleKeyName = GetKeyName(i);
                mods::isSettingMenuKey = false;
                break;
            }
        }
    }

    if (!mods::settingHotkeyFor.empty()) {
        for (int i = 1; i < 256; i++) {
            if (GetAsyncKeyState(i) & 0x8000) {
                if (mods::settingHotkeyFor == "ESP") {
                    mods::espHotkey = i;
                    mods::espHotkeyName = GetKeyName(i);
                }
                else if (mods::settingHotkeyFor == "Glow") {
                    mods::glowHotkey = i;
                    mods::glowHotkeyName = GetKeyName(i);
                }
                else if (mods::settingHotkeyFor == "BulletTP") {
                    mods::bulletTPHotkey = i;
                    mods::bulletTPHotkeyName = GetKeyName(i);
                }
                else if (mods::settingHotkeyFor == "Spinbot") {
                    mods::spinbotHotkey = i;
                    mods::spinbotHotkeyName = GetKeyName(i);
                }
                else if (mods::settingHotkeyFor == "Self-TimeDilation") {
                    mods::SelfTimeHotkey = i;
                    mods::SelfTimekeyName = GetKeyName(i);
                }
                mods::settingHotkeyFor = "";
                break;
            }
        }
    }

    DrawTransition(ImGui::GetBackgroundDrawList(), ImGui::GetForegroundDrawList());

    if (ShowMenu) {
        menu();
    }
    ImGui::EndFrame();

    // Render menu with error handling
    if (CurrentFrameContext.CommandAllocator && CurrentFrameContext.Resource) {
        hr = CurrentFrameContext.CommandAllocator->Reset();
        if (FAILED(hr)) {
            printf("hkPresent: Failed to reset command allocator, hr=0x%X (AMD may need driver update)\n", hr);
            return oPresent(pSwapChain, SyncInterval, Flags);
        }

        D3D12_RESOURCE_BARRIER Barrier = {};
        Barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
        Barrier.Flags = D3D12_RESOURCE_BARRIER_FLAG_NONE;
        Barrier.Transition.pResource = CurrentFrameContext.Resource;
        Barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
        Barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_PRESENT;
        Barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_RENDER_TARGET;

        hr = DirectX12Interface::CommandList->Reset(CurrentFrameContext.CommandAllocator, nullptr);
        if (FAILED(hr)) {
            printf("hkPresent: Failed to reset command list, hr=0x%X\n", hr);
            return oPresent(pSwapChain, SyncInterval, Flags);
        }

        DirectX12Interface::CommandList->ResourceBarrier(1, &Barrier);
        DirectX12Interface::CommandList->OMSetRenderTargets(1, &CurrentFrameContext.DescriptorHandle, FALSE, nullptr);
        DirectX12Interface::CommandList->SetDescriptorHeaps(1, &DirectX12Interface::DescriptorHeapImGuiRender);

        ImGui::Render();
        ImGui_ImplDX12_RenderDrawData(ImGui::GetDrawData(), DirectX12Interface::CommandList);

        Barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_RENDER_TARGET;
        Barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_PRESENT;
        DirectX12Interface::CommandList->ResourceBarrier(1, &Barrier);

        hr = DirectX12Interface::CommandList->Close();
        if (FAILED(hr)) {
            printf("hkPresent: Failed to close command list, hr=0x%X\n", hr);
            return oPresent(pSwapChain, SyncInterval, Flags);
        }

        DirectX12Interface::CommandQueue->ExecuteCommandLists(1, reinterpret_cast<ID3D12CommandList* const*>(&DirectX12Interface::CommandList));

        // Signal fence AFTER work is submitted
        ++DirectX12Interface::FrameFenceCounter;
        CurrentFrameContext.FenceValue = DirectX12Interface::FrameFenceCounter;
        hr = DirectX12Interface::CommandQueue->Signal(DirectX12Interface::Fence, CurrentFrameContext.FenceValue);
        if (FAILED(hr)) {
            printf("hkPresent: Failed to signal fence, hr=0x%X\n", hr);
            // Don't return error - let frame continue
        }
    }
    else {
        printf("hkPresent: Invalid frame context\n");
    }

    return oPresent(pSwapChain, SyncInterval, Flags);
}

void hkExecuteCommandLists(ID3D12CommandQueue* queue, UINT NumCommandLists, ID3D12CommandList* ppCommandLists) {
    if (!queue) {
        printf("hkExecuteCommandLists: Command queue is null\n");
        return;
    }
    if (!DirectX12Interface::CommandQueue) DirectX12Interface::CommandQueue = queue;
    oExecuteCommandLists(queue, NumCommandLists, ppCommandLists);
}

void APIENTRY hkDrawInstanced(ID3D12GraphicsCommandList* dCommandList, UINT VertexCountPerInstance, UINT InstanceCount, UINT StartVertexLocation, UINT StartInstanceLocation) {
    if (!dCommandList) {
        printf("hkDrawInstanced: Command list is null\n");
        return;
    }
    oDrawInstanced(dCommandList, VertexCountPerInstance, InstanceCount, StartVertexLocation, StartInstanceLocation);
}

void APIENTRY hkDrawIndexedInstanced(ID3D12GraphicsCommandList* dCommandList, UINT IndexCountPerInstance, UINT InstanceCount, UINT StartIndexLocation, INT BaseVertexLocation, UINT StartInstanceLocation) {
    if (!dCommandList) {
        printf("hkDrawIndexedInstanced: Command list is null\n");
        return;
    }
    oDrawIndexedInstanced(dCommandList, IndexCountPerInstance, InstanceCount, StartIndexLocation, BaseVertexLocation, StartInstanceLocation);
}

// **Main Thread and DLL Entry**
DWORD WINAPI MainThread(LPVOID lpParameter) {
    //std::this_thread::sleep_for(std::chrono::milliseconds(30000));
    bool WindowFocus = false;
    while (!WindowFocus) {
        DWORD ForegroundWindowProcessID;
        HWND fgWindow = GetForegroundWindow();
        if (!fgWindow) continue;
        GetWindowThreadProcessId(fgWindow, &ForegroundWindowProcessID);
        if (GetCurrentProcessId() == ForegroundWindowProcessID) {
            Process::ID = GetCurrentProcessId();
            Process::Handle = GetCurrentProcess();
            Process::Hwnd = fgWindow;

            RECT TempRect;
            if (GetWindowRect(Process::Hwnd, &TempRect)) {
                Process::WindowWidth = TempRect.right - TempRect.left;
                Process::WindowHeight = TempRect.bottom - TempRect.top;
            }

            char TempTitle[MAX_PATH];
            if (GetWindowText(Process::Hwnd, TempTitle, sizeof(TempTitle))) {
                Process::Title = TempTitle;
            }

            char TempClassName[MAX_PATH];
            if (GetClassName(Process::Hwnd, TempClassName, sizeof(TempClassName))) {
                Process::ClassName = TempClassName;
            }

            char TempPath[MAX_PATH];
            if (GetModuleFileNameEx(Process::Handle, NULL, TempPath, sizeof(TempPath))) {
                Process::Path = TempPath;
            }

            WindowFocus = true;
        }
        Sleep(100);
    }

    bool InitHook = false;
    while (!InitHook) {
        if (DirectX12::Init()) {
            if (!CreateHook(54, (void**)&oExecuteCommandLists, hkExecuteCommandLists) ||
                !CreateHook(140, (void**)&oPresent, hkPresent) ||
                !CreateHook(84, (void**)&oDrawInstanced, hkDrawInstanced) ||
                !CreateHook(85, (void**)&oDrawIndexedInstanced, hkDrawIndexedInstanced)) {
                printf("MainThread: Failed to create hooks\n");
            }
            else {
                InitHook = true;
            }
        }
        Sleep(100);
    }
    return 0;
}

void DisableAll() {
    MH_DisableHook(MH_ALL_HOOKS);

    // ImGui cleanup FIRST (while device is still valid)
    ImGui_ImplDX12_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();

    if (MethodsTable) {
        free(MethodsTable);
        MethodsTable = NULL;
    }

    // Fence event cleanup
    if (DirectX12Interface::FenceEvent) {
        CloseHandle(DirectX12Interface::FenceEvent);
        DirectX12Interface::FenceEvent = nullptr;
    }

    // Frame context cleanup
    if (DirectX12Interface::FrameContext) {
        for (size_t i = 0; i < DirectX12Interface::BuffersCounts; i++) {
            if (DirectX12Interface::FrameContext[i].CommandAllocator) {
                DirectX12Interface::FrameContext[i].CommandAllocator->Release();
                DirectX12Interface::FrameContext[i].CommandAllocator = nullptr;
            }
            if (DirectX12Interface::FrameContext[i].Resource) {
                DirectX12Interface::FrameContext[i].Resource->Release();
                DirectX12Interface::FrameContext[i].Resource = nullptr;
            }
        }
        delete[] DirectX12Interface::FrameContext;
        DirectX12Interface::FrameContext = nullptr;
    }

    // Descriptor heap cleanup
    if (DirectX12Interface::DescriptorHeapBackBuffers) {
        DirectX12Interface::DescriptorHeapBackBuffers->Release();
        DirectX12Interface::DescriptorHeapBackBuffers = nullptr;
    }
    if (DirectX12Interface::DescriptorHeapImGuiRender) {
        DirectX12Interface::DescriptorHeapImGuiRender->Release();
        DirectX12Interface::DescriptorHeapImGuiRender = nullptr;
    }
    if (DirectX12Interface::DescriptorHeapSRV) {
        DirectX12Interface::DescriptorHeapSRV->Release();
        DirectX12Interface::DescriptorHeapSRV = nullptr;
    }

    // Command list cleanup
    if (DirectX12Interface::CommandList) {
        DirectX12Interface::CommandList->Release();
        DirectX12Interface::CommandList = nullptr;
    }

    // Fence cleanup
    if (DirectX12Interface::Fence) {
        DirectX12Interface::Fence->Release();
        DirectX12Interface::Fence = nullptr;
    }

    // Device cleanup LAST
    if (DirectX12Interface::Device) {
        // Check for outstanding references (device might be holding resources)
        ULONG refCount = DirectX12Interface::Device->Release();
        DirectX12Interface::Device = nullptr;
        if (refCount > 0) {
            printf("DisableAll: Warning - Device had %u outstanding references\n", refCount);
        }
    }

    DirectX12Interface::IsInitialized = false;
    DirectX12Interface::HasErrors = false;
}

BOOL APIENTRY DllMain(HMODULE hModule, DWORD dwReason, LPVOID lpReserved) {
    switch (dwReason) {
    case DLL_PROCESS_ATTACH:
        DisableThreadLibraryCalls(hModule);
        Process::Module = hModule;
        if (FAILED(CoInitializeEx(NULL, COINIT_MULTITHREADED))) {
            printf("DllMain: Failed to initialize COM library\n");
            return FALSE;
        }

        //   InitModules();
         //  CreateThread(0, 0, CreateConsole, 0, 0, 0);
        CreateThread(0, 0, MainThread, 0, 0, 0);
        break;
    case DLL_PROCESS_DETACH:
        CoUninitialize();
        DisableAll();
        FreeLibraryAndExitThread(hModule, TRUE);
        break;
    case DLL_THREAD_ATTACH:
    case DLL_THREAD_DETACH:
        break;
    }
    return TRUE;
}