// SPDX-License-Identifier: GPL-3.0-only
// DXGI bootstrap, overlay-chain re-entry protection and Win32 input approach
// adapted from RepublicMP, commit 630775724abd5e3346eb59f9c66e2873128d74a4.
#include <windows.h>
#include <windowsx.h>
#include <shellapi.h>
#include <filesystem>
#include <wincodec.h>
#include <wrl/client.h>
#include <d3d11.h>
#include <dxgi1_2.h>
#include "../runtime/runtime.h"
#include "../plugin/terrain_tools_button.h"
#include "../core/blueprint_library.h"
#include <objbase.h>
#include "game_underlay.h"
#include "site_slope.h"
#include "ramp_preview.h"
#include "diagram_geometry.h"
#include "terrain_section_diagram.h"
#include "../core/precision_slope.h"
#include "../core/precision_dimensions.h"
#include "../core/uniform_ramp.h"
#include "../core/custom_ramp.h"
#include "../core/site_edit_history.h"
#include "imgui.h"
#include "mode_button_layout.h"
#include "ui_style_metrics.h"
#include "required_ui_glyphs.h"
#include "imgui_internal.h"
#include "imgui_impl_win32.h"
#include "../core/productivity.h"
#include "../core/user_settings.h"
#include "../core/localization.h"
#include "../core/optional_debug.h"
#include "../core/terrain_grid.h"
#include "imgui_impl_dx11.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <limits>
#include <iterator>
#include <initializer_list>
#include <mutex>
#include <string>
#include <vector>

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND,UINT,WPARAM,LPARAM);
namespace ew {
namespace {
using PresentFn = HRESULT (STDMETHODCALLTYPE*)(IDXGISwapChain*,UINT,UINT);
PresentFn originalPresent = nullptr;
bool gameUnderlayInstalled = false;
bool previewLinesUnderlay = false;
// Session-only UI state; no change to the original settings/save format.
bool showSlopeOnGrid = true;
Plan slopePreviewPlan{};
bool slopePreviewPlanValid = false;
ID3D11Device* device = nullptr;
ID3D11DeviceContext* context = nullptr;
ID3D11RenderTargetView* target = nullptr;
ID3D11ShaderResourceView* panelPaper = nullptr;
UINT panelPaperWidth = 0, panelPaperHeight = 0;
ID3D11ShaderResourceView* gameCursorArt = nullptr;
UINT gameCursorArtWidth = 0, gameCursorArtHeight = 0;
ID3D11ShaderResourceView* siteCancelIcon = nullptr;
ID3D11ShaderResourceView* siteRenameIcon = nullptr;
ID3D11ShaderResourceView* siteHideIcon = nullptr;
ID3D11ShaderResourceView* siteShowIcon = nullptr;
ID3D11ShaderResourceView* siteStatusWaitingIcon = nullptr;
ID3D11ShaderResourceView* siteStatusCompletedIcon = nullptr;
ID3D11ShaderResourceView* siteMoveUpIcon = nullptr;
ID3D11ShaderResourceView* siteMoveDownIcon = nullptr;
ID3D11ShaderResourceView* projectNewIcon = nullptr;
ID3D11ShaderResourceView* projectDeleteIcon = nullptr;
ID3D11ShaderResourceView* settingsIcon = nullptr;
HCURSOR cursorToRestore = nullptr;
bool systemCursorHiddenForPanel = false;
IDXGISwapChain* gameChain = nullptr;
ImGuiContext* gui = nullptr;
ImFont* selectedModeFont = nullptr;
HWND gameWindow = nullptr;
WNDPROC originalWndProc = nullptr;
std::recursive_mutex guiMutex;
RECT launcherRect{}, panelRect{}, settingsRect{}, popupRect{}, warningRect{};
RECT editorRect{},dimensionsRect{},dimensionsPopupRect{},blueprintRect{},sectionRect{};
bool sectionRectValid=false,sectionOpen=false,sectionMinimized=false;
Plan sectionOtherPreview{};bool sectionOtherPreviewValid=false;
const char* sectionOtherPreviewName="";unsigned sectionDirectionFrom=0,sectionDirectionToward=1;
void DrawSectionEditor(const Snapshot&,ImVec2);
void DrawSectionMap(const Snapshot&);
void CloseSection(const Snapshot&);
bool blueprintRectValid=false,blueprintOpen=false,blueprintMinimized=false;
uint64_t blueprintSerial=0,blueprintPending=0;
bool blueprintSaveCapture=false,blueprintPicking=false;
void OpenBlueprintLibrary();
void CloseBlueprintLibrary();
void RequestBlueprint(const Snapshot&,bool project,bool save);
void DrawBlueprintLibrary(const Snapshot&,ImVec2);
void DrawBlueprintMapPreview(const Snapshot&);
bool dimensionsRectValid=false,dimensionsPopupRectValid=false,dimensionsOpen=false,dimensionsMinimized=false;
unsigned rotationPivot=precision_dimensions::CenterPivot;
uint64_t dimensionsGeneration=~uint64_t{0},dimensionsSite=~uint64_t{0},dimensionsProject=~uint64_t{0},dimensionsOpenSerial=0;
RECT siteTableRect{}, facilityTableRect{};
bool siteTableRectValid=false, facilityTableRectValid=false;
RECT sitePointListRect{};
bool sitePointListRectValid=false;
RECT rampBodyRect{};
bool rampBodyRectValid=false;
bool panelRectValid = false;
bool settingsRectValid = false;
bool popupRectValid = false;
bool dismissProjectDialog = false;
bool warningRectValid = false;
terrainTools::ExtenderNotice extenderNotice;
bool editorRectValid = false;
bool panelMinimized = false, editorMinimized = false;
bool focusProjects=false, focusNewSite=false, focusLibrary=false;
bool PlanningWindowOpen() { return panelOpen || editorRectValid || blueprintRectValid; }
// Render-only collapse for a live Blueprint map tool. Never write manual minimize flags.
bool placementWindowsMinimized=false;
std::atomic<bool> editorWasDragged{false};
ui_layout::Layout layoutPreferences{};
bool layoutInitialized=false,layoutDirty=false;
unsigned layoutEpoch=0;
RECT projectBodyRect{},settingsBodyRect{};
bool projectBodyRectValid=false,settingsBodyRectValid=false;
struct LayoutDrag {ui_layout::Rect start{}; ImVec2 mouse{}; bool changed=false;};
LayoutDrag projectMove,projectResize,editorMove,editorResize,dimensionsMove,dimensionsResize,blueprintMove,blueprintResize,sectionMove,sectionResize,settingsMove,settingsResize;
void EnsureLayout() {if(!layoutInitialized){layoutPreferences=GetUiLayout();layoutInitialized=true;}}
void CommitLayout(){SetUiLayout(layoutPreferences);layoutDirty=false;}
// Absolute drag from the initial rectangle, so clamping does not accumulate drift.
void LayoutGrip(const char* id,ui_layout::Window& preference,ui_layout::Rect rect,ImVec2 display,bool project,bool resize,LayoutDrag& drag,float headerWidth=0.0f,bool markSiteDragged=true,float headerOffset=0.0f,float minWidth=550.0f,float leftMinWidth=0.0f)
{
    const ImVec2 pos=resize?ImVec2{project?rect.x+8.0f:rect.x+rect.w-24.0f,rect.y+rect.h-22.0f}:ImVec2{rect.x+2.0f+headerOffset,rect.y+2.0f};
    ImGui::SetCursorScreenPos(pos);
    ImGui::InvisibleButton(id,resize?ImVec2{16,16}:ImVec2{std::max(1.0f,headerWidth),44});
    if(ImGui::IsItemActivated()){drag.start=rect;drag.mouse=ImGui::GetIO().MousePos;drag.changed=false;}
    if(ImGui::IsItemActive()&&ImGui::IsMousePosValid()){
        const auto mouse=ImGui::GetIO().MousePos;
        const float dx=mouse.x-drag.mouse.x,dy=mouse.y-drag.mouse.y;
        if(std::abs(dx)>0.0f||std::abs(dy)>0.0f||drag.changed){
            const auto next=resize?(project?ui_layout::ResizeLeft(drag.start,dx,dy,display.x,display.y,true,leftMinWidth):ui_layout::ResizeRight(drag.start,dx,dy,display.x,display.y,minWidth)):ui_layout::Move(drag.start,dx,dy,display.x,display.y,preference);
            if(!(next==preference)){preference=next;drag.changed=true;layoutDirty=true;if(!project&&markSiteDragged)editorWasDragged=true;}
        }
    }
    if(ImGui::IsItemDeactivated()&&drag.changed){CommitLayout();drag.changed=false;}
    if(resize){
        const ImU32 color=ImGui::IsItemHovered()||ImGui::IsItemActive()?IM_COL32(105,65,35,255):IM_COL32(143,111,76,255);
        auto* draw=ImGui::GetWindowDrawList();
        for(float offset:{4.0f,8.0f,12.0f}){
            const float edge=project?pos.x+2.0f:pos.x+14.0f;
            draw->AddLine({edge,pos.y+16-offset},{edge+(project?offset:-offset),pos.y+16},color,1.5f);
        }
    }
}

bool escapeKeyDown = false;
bool escapeOwned = false;
bool panelShortcutOwned = false;
bool pickCancelledByEscape = false;
bool targetHeightEditing = false;
bool nameTextEditing = false;
bool settingsDistanceEditing = false;
bool showAllFacilities = false;
bool settingsOpen = false;
std::atomic<bool> areaPickCapture{false};
RECT siteHandleRects[MaxSitePoints]{};
unsigned siteHandlePointIndices[MaxSitePoints]{};
unsigned siteHandleRectCount=0;
unsigned draggingSitePoint=MaxSitePoints;
Point dragSitePoint{};
Point dragSitePointStart{};
bool draggingSitePointMoved=false;
bool draggingSitePointButtonHeld=false;
ULONGLONG dragSitePointArmedAt=0;
bool dragSitePointCommitPending=false;
ULONGLONG dragSitePointReleasedAt=0;
Point dragWholeSiteStart{};
Point dragWholeSiteFirstPoint{};
Point dragWholeSiteCursor{};
Point dragWholeSiteDelta{};
bool draggingWholeSiteMoved=false;
bool draggingWholeSiteButtonHeld=false;
bool dragWholeSiteCommitPending=false;
ULONGLONG dragWholeSiteReleasedAt=0;
bool GeometryDragPending(){return draggingSitePointButtonHeld||draggingWholeSiteButtonHeld||dragSitePointCommitPending||dragWholeSiteCommitPending;}

constexpr ULONGLONG SitePointSelectDebounceMs=250;
constexpr ULONGLONG SitePointPreviewCommitGraceMs=1000;
constexpr float WholeSiteDragThresholdMeters=0.5f;
constexpr float SitePointHitRadiusPixels=20.0f;
constexpr float SiteEdgeInsertionMinSpacingMeters=MinSitePointSpacing*3.0f;
struct SiteEdgePreview { unsigned edge=MaxSitePoints; float t=0.0f; ImVec2 screen{}; Point point{}; float distanceSquared=0.0f; };
uint64_t frameGeneration = 0;
thread_local int presentDepth = 0;
ImU32 CutWireColor() { return HighContrastColors()?IM_COL32(255,105,0,255):IM_COL32(255,159,67,255); }
ImU32 FillWireColor() { return HighContrastColors()?IM_COL32(255,211,0,255):IM_COL32(62,221,166,255); }
bool Project(const Snapshot& s,Point p,ImVec2* out);
void Send(Action action, float value = 0)
{
    if(action==Action::Select || action==Action::NewSite || action==Action::Sample || action==Action::InspectBuilding) pickCancelledByEscape=false;
    Enqueue({action,value,frameGeneration});
}
void SendPickCommand(Action action,const Snapshot& s)
{
    if(action==Action::SampleSiteTarget)pickCancelledByEscape=false;
    Command command{action,0,s.generation,s.creatingSite?0:s.editingSiteId};
    command.expectedNamedProjectId=s.selectedNamedProjectId;
    command.expectedPickMode=s.mode;
    command.expectedRevision=s.revision;
    Enqueue(command);
}
void SendProject(Action action,uint64_t projectId) { Enqueue({action,0,frameGeneration,projectId}); }
void SendProjectValue(Action action,uint64_t projectId,float value)
{
    Command command{};command.action=action;command.value=value;command.generation=frameGeneration;command.projectId=projectId;Enqueue(command);
}
void SendSitePointValue(uint64_t projectId,unsigned pointIndex,float value,bool adjust=false,bool allSitePoints=false)
{
    Command command{};command.action=adjust?Action::AdjustSitePointTarget:Action::SetSitePointTarget;command.value=value;command.projectId=projectId;
    command.pointIndex=pointIndex;command.allSitePoints=allSitePoints;command.generation=frameGeneration;Enqueue(command);
}
void SendSitePointCommand(Action action,uint64_t projectId,unsigned pointIndex,Point point={},bool additive=false)
{
    Command command{};command.action=action;command.projectId=projectId;command.pointIndex=pointIndex;
    command.point=point;command.value=additive?1.0f:0.0f;command.generation=frameGeneration;Enqueue(command);
}

void SendSitePointSelection(uint64_t projectId,uint32_t selectionMask,unsigned selectedPoint)
{
    Command command{};command.action=Action::SetSitePointSelection;command.projectId=projectId;
    command.sitePointSelectionMask=selectionMask;command.pointIndex=selectedPoint;command.generation=frameGeneration;Enqueue(command);
}
void SendPrecisionGeometry(const Snapshot& s,Action action,unsigned pivot,double degrees,double length=0,double width=0)
{
    Command command{};command.action=action;command.generation=s.generation;
    command.projectId=s.creatingSite?0:s.editingSiteId;command.expectedRevision=s.revision;
    command.expectedNamedProjectId=s.selectedNamedProjectId;command.pointIndex=pivot;
    command.rotationDegrees=degrees;command.dimensionsLength=length;command.dimensionsWidth=width;Enqueue(command);
}
void SendWholeSiteMove(uint64_t projectId,Point delta)
{
    Command command{};command.action=Action::MoveSiteShape;command.projectId=projectId;command.point=delta;command.generation=frameGeneration;Enqueue(command);
}
void SendProjectText(Action action,uint64_t projectId,const char* text)
{
    Command command{};command.action=action;command.generation=frameGeneration;command.projectId=projectId;
    if(text)strncpy_s(command.text,text,_TRUNCATE);
    Enqueue(command);
}
bool CursorSiteVisible(const Snapshot& s,uint64_t id)
{
    if(!id)return false;
    for(size_t i=0;i<s.projectCount;++i)if(s.projects[i].id==id)return s.projects[i].visible;
    return false;
}
bool FindSiteEdgeAtScreen(const Snapshot& s,float x,float y,SiteEdgePreview* result)
{
    if(!result||!s.siteEditorOpen||s.mode!=PickMode::None||!s.editorPlan.complete||s.editorPlan.pointCount<3
        ||(!s.creatingSite&&(!CursorSiteVisible(s,s.editingSiteId)||s.projectStatus==ProjectStatus::Completed)))return false;
    constexpr float hitRadius=12.0f;
    const float maxDistanceSquared=hitRadius*hitRadius;
    SiteEdgePreview best{};best.distanceSquared=maxDistanceSquared;
    bool found=false;
    const auto& plan=s.editorPlan;
    for(unsigned i=0;i<plan.pointCount;++i) {
        const auto& a=plan.points[i];
        const auto& b=plan.points[(i+1)%plan.pointCount];
        const double dx=static_cast<double>(b.x)-a.x,dz=static_cast<double>(b.z)-a.z;
        const double lengthSquared=dx*dx+dz*dz;
        if(lengthSquared<4.0*SiteEdgeInsertionMinSpacingMeters*SiteEdgeInsertionMinSpacingMeters)continue;
        ImVec2 screenA{},screenB{};
        if(!Project(s,a,&screenA)||!Project(s,b,&screenB))continue;
        const double edgeLength=std::sqrt(lengthSquared);
        const double minT=SiteEdgeInsertionMinSpacingMeters/edgeLength,maxT=1.0-minT;
        auto pointAt=[&](double t) {return Point{static_cast<float>(a.x+t*(b.x-a.x)),static_cast<float>(a.y+t*(b.y-a.y)),static_cast<float>(a.z+t*(b.z-a.z))};};
        auto distanceAt=[&](double t,ImVec2* projected) {
            ImVec2 screen{};if(!Project(s,pointAt(t),&screen))return std::numeric_limits<float>::infinity();
            if(projected)*projected=screen;
            const float ex=x-screen.x,ey=y-screen.y;return ex*ex+ey*ey;
        };
        double low=minT,high=maxT;
        for(int iteration=0;iteration<20;++iteration) {
            const double left=low+(high-low)/3.0,right=high-(high-low)/3.0;
            if(distanceAt(left,nullptr)<distanceAt(right,nullptr))high=right;else low=left;
        }
        const double t=(low+high)*0.5;
        ImVec2 projected{};const float distanceSquared=distanceAt(t,&projected);
        if(distanceSquared>=best.distanceSquared)continue;
        best.edge=i;best.t=static_cast<float>(t);
        best.screen=projected;
        best.point=pointAt(t);
        best.distanceSquared=distanceSquared;found=true;
    }
    if(found)*result=best;
    return found;
}
void SendProjectAction(Action action,uint64_t projectId)
{
    SendProject(action,projectId);
}
const char* ProjectStatusName(ProjectStatus status)
{
    switch(status) {
    case ProjectStatus::Queued:return "Queued";
    case ProjectStatus::Running:return "Running";
    case ProjectStatus::Paused:return "Paused";
    case ProjectStatus::Waiting:return "Waiting";
    case ProjectStatus::Completed:return "Completed";
    default:return "Draft";
    }
}
bool ProjectCanMove(ProjectStatus status)
{
    return status==ProjectStatus::Queued||status==ProjectStatus::Running||status==ProjectStatus::Waiting||status==ProjectStatus::Paused;
}
void NativeTooltip(const char* text,float wrapWidth=460.0f)
{
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,{4.0f,2.0f});
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize,1.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding,1.0f);
    ImGui::PushStyleColor(ImGuiCol_PopupBg,{0.96f,0.88f,0.77f,1.0f});
    ImGui::PushStyleColor(ImGuiCol_Border,{0.58f,0.43f,0.30f,0.85f});
    ImGui::PushStyleColor(ImGuiCol_Text,{0.25f,0.21f,0.17f,1.0f});
    ImGui::BeginTooltip();
    ImGui::PushTextWrapPos(ImGui::GetCursorPosX()+std::min(wrapWidth,ImGui::GetIO().DisplaySize.x*0.75f));
    ImGui::TextUnformatted(text);ImGui::PopTextWrapPos();ImGui::EndTooltip();
    ImGui::PopStyleColor(3);ImGui::PopStyleVar(3);
}
// Visible help diameter follows the normal font size, not the height of its button.
float InfoIconDiameter() { return ui_style_metrics::InfoDiameter(ImGui::GetFontSize()); }
float WarningIconDiameter() { return ui_style_metrics::WarningDiameter(ImGui::GetFontSize()); }
bool GameIconButton(const char* id,ID3D11ShaderResourceView* texture,const char* fallback,const char* tooltip,ImVec2 size={30,30},bool transparentBackground=false,float tooltipWidth=460.0f)
{
    const bool informationIcon=fallback[0]=='i'&&(fallback[1]=='\0'||fallback[1]=='#');
    const auto pos=ImGui::GetCursorScreenPos();
    if(informationIcon) {
        const float diameter=InfoIconDiameter();
        // SameLine() retains the preceding item's bounds. Use those bounds,
        // rather than its frame padding, to center on text or a control.
        const bool sameLine=!transparentBackground&&ImGui::GetCurrentWindow()->DC.IsSameLine;
        const auto previousMin=ImGui::GetItemRectMin(),previousMax=ImGui::GetItemRectMax();
        const auto placement=ui_style_metrics::PlaceHelp(pos.y,previousMin.y,previousMax.y,diameter,sameLine);
        ImGui::PushID(id);
        const bool pressed=ImGui::InvisibleButton("##InfoIcon",{diameter,placement.slotHeight});
        const bool hovered=ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled);
        ImGui::PopID();
        auto* draw=ImGui::GetWindowDrawList();
        const ImVec2 center{pos.x+diameter*0.5f,placement.centerY};
        const float radius=diameter*0.5f-0.5f;
        const ImU32 blue=ImGui::GetColorU32(ImVec4{57/255.0f,137/255.0f,219/255.0f,1.0f});
        const ImU32 outline=ImGui::GetColorU32(ImVec4{40/255.0f,99/255.0f,149/255.0f,1.0f});
        const ImU32 white=ImGui::GetColorU32(ImVec4{1,1,1,1});
        draw->AddCircleFilled(center,radius,blue,24);
        draw->AddCircle(center,radius,outline,24,1.0f);
        draw->AddCircleFilled({center.x,center.y-radius*0.48f},radius*0.14f,white,12);
        draw->AddRectFilled({center.x-radius*0.13f,center.y-radius*0.16f},{center.x+radius*0.13f,center.y+radius*0.55f},white,0.6f);
        if(hovered&&tooltip)NativeTooltip(tooltip,tooltipWidth);
        return pressed;
    }
    const bool hovered=ImGui::IsMouseHoveringRect(pos,{pos.x+size.x,pos.y+size.y},true);
    bool pressed=false;
    if(!texture) {
        ImGui::PushID(id);
        pressed=ImGui::Button(fallback,size);
        ImGui::PopID();
    } else {
        const ImTextureRef image(static_cast<ImTextureID>(reinterpret_cast<intptr_t>(texture)));
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,{0,0});
        ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize,0.0f);
        ImGui::PushStyleColor(ImGuiCol_Button,{0,0,0,0});
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered,{0,0,0,0});
        ImGui::PushStyleColor(ImGuiCol_ButtonActive,{0,0,0,0});
        const ImVec4 background=transparentBackground?ImVec4{0,0,0,0}:(hovered?ImVec4{1,1,1,1}:ImVec4{0.82f,0.82f,0.82f,1});
        pressed=ImGui::ImageButton(id,image,size,{0,0},{1,1},background,ImVec4{1,1,1,1});
        ImGui::PopStyleColor(3);ImGui::PopStyleVar(2);
    }
    if(hovered&&tooltip) NativeTooltip(tooltip,tooltipWidth);
    return pressed;
}
bool Hit(const RECT& rect, LPARAM point)
{
    const POINT p = {GET_X_LPARAM(point),GET_Y_LPARAM(point)};
    return PtInRect(&rect,p) != FALSE;
}
void RememberTableRect(RECT* rect,bool* valid,ImVec2 min,ImVec2 size)
{
    if(!rect||!valid||size.x<=0.0f||size.y<=0.0f) { if(valid)*valid=false; return; }
    *rect={static_cast<LONG>(min.x),static_cast<LONG>(min.y),
        static_cast<LONG>(min.x+size.x),static_cast<LONG>(min.y+size.y)};
    *valid=true;
}
bool DimensionsUiHit(LPARAM point)
{
    return (dimensionsRectValid&&Hit(dimensionsRect,point))||(dimensionsPopupRectValid&&Hit(dimensionsPopupRect,point))||(blueprintRectValid&&Hit(blueprintRect,point))||(sectionRectValid&&Hit(sectionRect,point));
}
bool CursorOverEarthworksUi(LPARAM point)
{
    return Hit(launcherRect,point)
        ||(panelOpen&&panelRectValid&&Hit(panelRect,point))
        ||(panelOpen&&settingsRectValid&&Hit(settingsRect,point))
        ||(panelOpen&&popupRectValid&&Hit(popupRect,point))
        ||(warningRectValid&&Hit(warningRect,point))
        ||(editorRectValid&&Hit(editorRect,point))||DimensionsUiHit(point);
}
bool CursorOnEditingSite(const Snapshot& s);
unsigned SitePointHandleAt(float x,float y);
bool SitePointMoveAllowed(const Snapshot& s)
{
    return s.creatingSite||s.projectStatus==ProjectStatus::Queued||s.projectStatus==ProjectStatus::Running
        ||s.projectStatus==ProjectStatus::Waiting||s.projectStatus==ProjectStatus::Paused;
}
Point SiteDrawingCursor(const Snapshot& s)
{
    if(!s.creatingSite||!s.lockToGrid||!s.terrainGridValid)return s.cursor;
    TerrainGrid grid{};
    grid.originX=s.terrainGridOriginX;grid.originZ=s.terrainGridOriginZ;
    grid.stepX=s.terrainGridStepX;grid.stepZ=s.terrainGridStepZ;
    return SnapToTerrainGrid(s.cursor,grid);
}
bool BuildDraggedSitePlan(const Plan& source,unsigned pointIndex,Point cursor,Plan* output);
bool KeyboardShortcutPassesThrough(UINT message,WPARAM key)
{
    if(message==WM_SYSKEYDOWN||message==WM_SYSKEYUP||message==WM_SYSCHAR||message==WM_SYSDEADCHAR)return true;
    return key==VK_ESCAPE||(key>=VK_F1&&key<=VK_F24)||key==VK_PAUSE||key==VK_SNAPSHOT;
}
bool RotationModifierDown()
{
    return (GetKeyState(VK_CONTROL)&0x8000)!=0
        &&!(GetKeyState(VK_SHIFT)&0x8000)&&!(GetKeyState(VK_MENU)&0x8000);
}
bool WorldHit(LPARAM point)
{
    RECT client{}; GetClientRect(gameWindow,&client);
    const int x=GET_X_LPARAM(point),y=GET_Y_LPARAM(point);
    return x>65 && y>85 && y<client.bottom-90
        && !(x>client.right-300 && y>client.bottom-210);
}
void RememberRect(RECT* rect)
{
    const auto p = ImGui::GetWindowPos(), s = ImGui::GetWindowSize();
    *rect = {static_cast<LONG>(p.x),static_cast<LONG>(p.y),static_cast<LONG>(p.x+s.x),static_cast<LONG>(p.y+s.y)};
}
LRESULT CALLBACK WindowProc(HWND window,UINT message,WPARAM wParam,LPARAM lParam)
{
    std::lock_guard<std::recursive_mutex> lock(guiMutex);
    if (message == WM_KILLFOCUS) panelShortcutOwned = false;
    if (message == WM_KEYDOWN && wParam == VK_OEM_COMMA) {
        if (panelShortcutOwned) return TRUE;
        const bool firstPress = (lParam & (1L << 30)) == 0;
        const bool ctrlOnly = (GetKeyState(VK_CONTROL) & 0x8000) &&
            !(GetKeyState(VK_SHIFT) & 0x8000) && !(GetKeyState(VK_MENU) & 0x8000) &&
            !(GetKeyState(VK_LWIN) & 0x8000) && !(GetKeyState(VK_RWIN) & 0x8000);
        if (firstPress && ctrlOnly && !popupRectValid && GetForegroundWindow() == window) {
            const auto& snapshot=ReadSnapshot();
            if (snapshot.ready && !snapshot.terrainMismatchWarning) {
                panelShortcutOwned = true;
                if (panelMinimized) {
                    panelMinimized = false;
                }
                focusProjects=true;
                if (!panelOpen.exchange(true)) EW_DEBUG_LOG("earthworks  planning panel opened with Ctrl+comma");
                return TRUE;
            }
        }
    }
    if (panelShortcutOwned && wParam == VK_OEM_COMMA && (message == WM_KEYUP || message == WM_SYSKEYUP)) {
        panelShortcutOwned = false;
        return TRUE;
    }
    if (panelShortcutOwned && message == WM_CHAR && wParam == L',') return TRUE;
    auto* previous = ImGui::GetCurrentContext();
    ImGui::SetCurrentContext(gui);
    ImGui_ImplWin32_WndProcHandler(window,message,wParam,lParam);
    // The render pass normally updates keyboardCapture after drawing the
    // widgets. Set it here too, before the game can poll C3D_INPUT for this
    // key, to cover the first key typed immediately after focusing a field.
    if(PlanningWindowOpen() && ImGui::GetIO().WantTextInput) keyboardCapture=true;
    const bool mousePositionMessage=message==WM_LBUTTONDOWN||message==WM_LBUTTONUP||message==WM_LBUTTONDBLCLK||message==WM_MOUSEMOVE;
    NativeUiOcclusionInfo nativeUiInfo{};
    const bool nativeUiOccluded=mousePositionMessage
        &&NativeUiOccludes(static_cast<float>(GET_X_LPARAM(lParam)),static_cast<float>(GET_Y_LPARAM(lParam)),&nativeUiInfo);
    const bool launcherOrWarningHit = mousePositionMessage &&
        (Hit(launcherRect, lParam) || (warningRectValid && Hit(warningRect, lParam)));
    const auto& inputSnapshot=ReadSnapshot();
    const bool drawingNewSite=inputSnapshot.creatingSite&&inputSnapshot.mode==PickMode::DrawSite;
    const bool wheelMessage=message==WM_MOUSEWHEEL||message==WM_MOUSEHWHEEL;
    bool wheelOverEarthworksTable=false;
    if(wheelMessage&&PlanningWindowOpen()) {
        POINT cursor{GET_X_LPARAM(lParam),GET_Y_LPARAM(lParam)};
        if(ScreenToClient(window,&cursor)) {
            RECT client{};GetClientRect(window,&client);
            const ImVec2 display=ImGui::GetIO().DisplaySize;
            const float scaleX=client.right>0?display.x/static_cast<float>(client.right):1.0f;
            const float scaleY=client.bottom>0?display.y/static_cast<float>(client.bottom):1.0f;
            const POINT imguiCursor{static_cast<LONG>(cursor.x*scaleX),static_cast<LONG>(cursor.y*scaleY)};
            const bool projectBodyHit=projectBodyRectValid&&PtInRect(&projectBodyRect,imguiCursor)!=FALSE;
            const bool rampBodyHit=rampBodyRectValid&&PtInRect(&rampBodyRect,imguiCursor)!=FALSE;
            const bool siteHit=projectBodyHit&&siteTableRectValid&&PtInRect(&siteTableRect,imguiCursor)!=FALSE;
            const bool facilityHit=projectBodyHit&&facilityTableRectValid&&PtInRect(&facilityTableRect,imguiCursor)!=FALSE;
            const bool pointListHit=rampBodyHit&&sitePointListRectValid&&PtInRect(&sitePointListRect,imguiCursor)!=FALSE;
            wheelOverEarthworksTable=(settingsBodyRectValid&&PtInRect(&settingsBodyRect,imguiCursor)!=FALSE)||siteHit||facilityHit||pointListHit||rampBodyHit||projectBodyHit||(dimensionsRectValid&&PtInRect(&dimensionsRect,imguiCursor)!=FALSE)||(dimensionsPopupRectValid&&PtInRect(&dimensionsPopupRect,imguiCursor)!=FALSE)||(blueprintRectValid&&PtInRect(&blueprintRect,imguiCursor)!=FALSE)||(sectionRectValid&&PtInRect(&sectionRect,imguiCursor)!=FALSE);
            if(wheelOverEarthworksTable)
                tableWheelCaptureUntilMs.store(GetTickCount64()+250,std::memory_order_release);
#if defined(EARTHWORKS_DEVELOPER_UI)
            if(host&&host->log)EW_DEBUG_LOG("earthworks table-wheel client=%ld,%ld imgui=%ld,%ld scale=%.3f,%.3f site=%d[%ld,%ld,%ld,%ld] facility=%d[%ld,%ld,%ld,%ld] swallowed=%d",
                cursor.x,cursor.y,imguiCursor.x,imguiCursor.y,scaleX,scaleY,static_cast<int>(siteHit||pointListHit),siteTableRect.left,siteTableRect.top,siteTableRect.right,siteTableRect.bottom,
                static_cast<int>(facilityHit),facilityTableRect.left,facilityTableRect.top,facilityTableRect.right,facilityTableRect.bottom,static_cast<int>(wheelOverEarthworksTable));
#endif
        }
    }
    // Reuse the player-tested native axis suppression for owned rotation events.
    bool rotationWheelOwned=false;
    if(wheelMessage) {
        rotationWheelCaptureUntilMs.store(0,std::memory_order_release);
        if(message==WM_MOUSEWHEEL&&GET_WHEEL_DELTA_WPARAM(wParam)!=0
            &&!popupRectValid&&PlanningWindowOpen()&&inputSnapshot.ready&&inputSnapshot.cursorValid
            &&!inputSnapshot.terrainMismatchWarning&&RotationModifierDown()
            &&GetForegroundWindow()==window&&!wheelOverEarthworksTable&&!GeometryDragPending()) {
            POINT cursor{GET_X_LPARAM(lParam),GET_Y_LPARAM(lParam)};
            if(ScreenToClient(window,&cursor)) {
                const LPARAM clientPoint=MAKELPARAM(cursor.x,cursor.y);
                const bool blueprint=inputSnapshot.mode==PickMode::BlueprintReference&&inputSnapshot.blueprintPreview;
                const bool site=inputSnapshot.siteEditorOpen&&inputSnapshot.canApplyUniformRamp
                    &&inputSnapshot.mode==PickMode::None&&inputSnapshot.editorPlan.complete
                    &&(inputSnapshot.creatingSite||CursorSiteVisible(inputSnapshot,inputSnapshot.editingSiteId))
                    &&inputSnapshot.editorPlan.Contains(inputSnapshot.cursor.x,inputSnapshot.cursor.z);
                if((blueprint||site)&&WorldHit(clientPoint)&&!CursorOverEarthworksUi(clientPoint)
                    &&!NativeUiOccludes(static_cast<float>(cursor.x),static_cast<float>(cursor.y))) {
                    rotationWheelOwned=true;
                    rotationWheelCaptureUntilMs.store(GetTickCount64()+250,std::memory_order_release);
                    Command command{};
                    command.action=blueprint?Action::RotateBlueprintWheel:Action::RotateSiteWheel;
                    command.generation=inputSnapshot.generation;
                    command.rotationDegrees=precision_dimensions::WheelDegrees(GET_WHEEL_DELTA_WPARAM(wParam));
                    if(blueprint)command.blueprintRequest=inputSnapshot.blueprintPreviewRequest;
                    else {
                        command.projectId=inputSnapshot.creatingSite?0:inputSnapshot.editingSiteId;
                        command.expectedNamedProjectId=inputSnapshot.selectedNamedProjectId;
                        command.expectedRevision=inputSnapshot.revision;
                        command.pointIndex=rotationPivot<inputSnapshot.editorPlan.pointCount?rotationPivot:precision_dimensions::CenterPivot;
                    }
                    if(!Enqueue(command))EW_DEBUG_LOG("earthworks rotation wheel command queue full");
                }
            }
        }
    }
    unsigned handleIndex=MaxSitePoints;
    // While Free draw is armed, nearby draft vertices are not selection
    // targets: every map click must reach Action::Pick so it can append the
    // cursor's (possibly grid-snapped) point or close at the first vertex.
    if(mousePositionMessage&&!popupRectValid&&!launcherOrWarningHit&&!nativeUiOccluded&&!drawingNewSite&&inputSnapshot.mode!=PickMode::BlueprintReference&&inputSnapshot.mode!=PickMode::SectionReference&&!DimensionsUiHit(lParam)) {
        RECT client{};GetClientRect(window,&client);
        const ImVec2 display=ImGui::GetIO().DisplaySize;
        const float scaleX=client.right>0?display.x/static_cast<float>(client.right):1.0f;
        const float scaleY=client.bottom>0?display.y/static_cast<float>(client.bottom):1.0f;
        handleIndex=SitePointHandleAt(static_cast<float>(GET_X_LPARAM(lParam))*scaleX,
            static_cast<float>(GET_Y_LPARAM(lParam))*scaleY);
    }
    const bool shiftDown=(GetKeyState(VK_SHIFT)&0x8000)!=0;
    bool edgeInsertHandled=false,clickedSiteEdge=false;
    SiteEdgePreview clickedEdge{};
    if(message==WM_LBUTTONDOWN&&!popupRectValid&&!launcherOrWarningHit&&!nativeUiOccluded&&!drawingNewSite&&handleIndex>=MaxSitePoints&&!DimensionsUiHit(lParam)&&GetForegroundWindow()==gameWindow) {
        const auto& snapshot=inputSnapshot;
        clickedSiteEdge=FindSiteEdgeAtScreen(snapshot,static_cast<float>(GET_X_LPARAM(lParam)),static_cast<float>(GET_Y_LPARAM(lParam)),&clickedEdge);
        if(clickedSiteEdge&&!shiftDown) {
            SendSitePointCommand(Action::AddSitePoint,snapshot.editingSiteId,clickedEdge.edge,clickedEdge.point,true);
            edgeInsertHandled=true;
        }
    }
    bool startedWholeSiteDrag=false;
    if(message==WM_LBUTTONDOWN&&!popupRectValid&&!nativeUiOccluded&&!drawingNewSite&&!edgeInsertHandled&&handleIndex>=MaxSitePoints
        &&GetForegroundWindow()==gameWindow&&shiftDown) {
        const auto& snapshot=inputSnapshot;
        const bool editable=snapshot.siteEditorOpen&&snapshot.mode==PickMode::None&&snapshot.editorPlan.complete
            &&(snapshot.creatingSite||(CursorSiteVisible(snapshot,snapshot.editingSiteId)&&snapshot.projectStatus!=ProjectStatus::Completed));
        const bool uiHit=CursorOverEarthworksUi(lParam);
        if(editable&&!uiHit&&WorldHit(lParam)&&snapshot.cursorValid
            &&(snapshot.editorPlan.Contains(snapshot.cursor.x,snapshot.cursor.z)||clickedSiteEdge)) {
            draggingWholeSiteButtonHeld=true;draggingWholeSiteMoved=false;dragWholeSiteCommitPending=false;
            dragWholeSiteStart=snapshot.cursor;dragWholeSiteFirstPoint=snapshot.editorPlan.points[0];
            dragWholeSiteCursor=snapshot.cursor;dragWholeSiteDelta={};startedWholeSiteDrag=true;
        }
    }
    bool over=launcherOrWarningHit||(panelRectValid&&Hit(panelRect,lParam))||(settingsRectValid&&Hit(settingsRect,lParam))||(popupRectValid&&Hit(popupRect,lParam))||(editorRectValid&&Hit(editorRect,lParam))||DimensionsUiHit(lParam)||handleIndex<MaxSitePoints||edgeInsertHandled||draggingSitePointButtonHeld||draggingWholeSiteButtonHeld||startedWholeSiteDrag;
    if (message == WM_KILLFOCUS) { rotationWheelCaptureUntilMs.store(0,std::memory_order_release);mouseCapture=false; keyboardCapture=false; leftRelease=false; draggingWholeSiteButtonHeld=false;draggingWholeSiteMoved=false;dragWholeSiteCommitPending=false;escapeKeyDown=false; escapeOwned=false; escapeCapture=false; if(systemCursorHiddenForPanel&&cursorToRestore)SetCursor(cursorToRestore);systemCursorHiddenForPanel=false;cursorToRestore=nullptr; }
    bool escapeMessage=false;
    if(message==WM_KEYDOWN && wParam==VK_ESCAPE) {
        if(!escapeKeyDown) {
            escapeKeyDown=true;
            if(extenderNotice.visible && warningRectValid) {
                escapeOwned=true;
                escapeCapture=true;
                extenderNotice.visible=false;
            } else if(PlanningWindowOpen()) {
                escapeOwned=true;
                escapeCapture=true;
                // A popup owns the entire key press, including when a draft is paused.
                if(popupRectValid||gui->OpenPopupStack.Size) {
                    dismissProjectDialog=popupRectValid&&gui->OpenPopupStack.Size<=1;
                }
                else if(areaPickCapture) { mapPickCapture=false;areaPickCapture=false;pickCancelledByEscape=true; Send(Action::CancelPick); }
                else if(sectionOpen){sectionOpen=false;sectionRectValid=false;}
                else if(panelOpen&&!settingsOpen&&gui->NavWindow
                    &&gui->NavWindow->RootWindow==ImGui::FindWindowByName("##EarthworksPanel")) {
                    panelOpen=false;panelRectValid=false;keyboardCapture=false;
                }
                else if(blueprintOpen)CloseBlueprintLibrary();
                else if(dimensionsOpen){dimensionsOpen=false;dimensionsRectValid=false;dimensionsPopupRectValid=false;}
                else if(settingsOpen) { settingsOpen=false;settingsRectValid=false; }
                else if(editorRectValid) { keyboardCapture=false;Send(Action::CloseSiteEditor); }
                else { panelOpen=false; panelRectValid=false;settingsRectValid=false; keyboardCapture=false; pickCancelledByEscape=false;EW_DEBUG_LOG("earthworks  planning panel closed with Escape"); }
            }
        }
        escapeMessage=escapeOwned;
    } else if(message==WM_KEYUP && wParam==VK_ESCAPE) {
        escapeKeyDown=false;
        escapeMessage=escapeOwned||keyboardCapture;
        if(escapeOwned) escapeCapture=false;
        escapeOwned=false;
    }
    // Keep the game cursor live during a point drag. Capturing relative mouse
    // input while the cursor crosses another point handle stalls the terrain
    // cursor, so the preview can appear to move only when the drag ends.
    if (message == WM_MOUSEMOVE) mouseCapture=over&&!draggingSitePointButtonHeld;
    const bool leftMessage = message == WM_LBUTTONDOWN || message == WM_LBUTTONUP || message == WM_LBUTTONDBLCLK;
    if(message==WM_LBUTTONDOWN&&handleIndex<MaxSitePoints&&GetForegroundWindow()==gameWindow) {
        const auto& snapshot=ReadSnapshot();
        if(handleIndex==0&&snapshot.creatingSite&&snapshot.mode==PickMode::DrawSite
            &&snapshot.shapeMode==SiteShapeMode::FreeDraw&&snapshot.plan.pointCount>=3) {
            draggingSitePoint=static_cast<unsigned>(MaxSitePoints);
            draggingSitePointMoved=false;
            draggingSitePointButtonHeld=false;
            SendPickCommand(Action::Pick,snapshot);
        } else {
        const uint32_t pointBit=1u<<handleIndex;
        const bool wasSoleSelected=!shiftDown&&snapshot.selectedSitePoint==handleIndex&&snapshot.selectedSitePointsMask==pointBit;
        draggingSitePoint=!shiftDown&&SitePointMoveAllowed(snapshot)?handleIndex:static_cast<unsigned>(MaxSitePoints);
        draggingSitePointButtonHeld=draggingSitePoint<MaxSitePoints;
        dragSitePointCommitPending=false;
        dragWholeSiteCommitPending=false;
        dragSitePointArmedAt=draggingSitePoint<MaxSitePoints?GetTickCount64()+(wasSoleSelected?0:SitePointSelectDebounceMs):0;
        draggingSitePointMoved=false;dragSitePoint=snapshot.cursor;dragSitePointStart=snapshot.cursor;
        SendSitePointCommand(Action::SelectSitePoint,snapshot.editingSiteId,handleIndex,{},shiftDown);
        }
    }
    if(message==WM_MOUSEMOVE&&!nativeUiOccluded&&draggingSitePointButtonHeld&&draggingSitePoint<MaxSitePoints&&(wParam&MK_LBUTTON)) {
        const auto& snapshot=ReadSnapshot();
        if(!SitePointMoveAllowed(snapshot)) {
            draggingSitePointButtonHeld=false;draggingSitePoint=static_cast<unsigned>(MaxSitePoints);
            draggingSitePointMoved=false;dragSitePointArmedAt=0;dragSitePointCommitPending=false;
            SetInteractiveSitePreview(0,nullptr);
        } else if(snapshot.cursorValid) {
            dragSitePoint=snapshot.cursor;
            const float dx=dragSitePoint.x-dragSitePointStart.x,dz=dragSitePoint.z-dragSitePointStart.z;
            if(GetTickCount64()>=dragSitePointArmedAt&&dx*dx+dz*dz>0.25f)draggingSitePointMoved=true;
            if(draggingSitePointMoved&&snapshot.siteEditorOpen&&draggingSitePoint<snapshot.editorPlan.pointCount) {
                Plan livePlan{};
                if(BuildDraggedSitePlan(snapshot.editorPlan,draggingSitePoint,dragSitePoint,&livePlan))
                    SetInteractiveSitePreview(snapshot.creatingSite?0:snapshot.editingSiteId,&livePlan);
            }
        }
    }
    if(message==WM_MOUSEMOVE&&!nativeUiOccluded&&draggingWholeSiteButtonHeld&&(wParam&MK_LBUTTON)) {
        const auto& snapshot=ReadSnapshot();if(snapshot.cursorValid) {
            dragWholeSiteCursor=snapshot.cursor;
            dragWholeSiteDelta={dragWholeSiteCursor.x-dragWholeSiteStart.x,0.0f,dragWholeSiteCursor.z-dragWholeSiteStart.z};
            draggingWholeSiteMoved=dragWholeSiteDelta.x*dragWholeSiteDelta.x+dragWholeSiteDelta.z*dragWholeSiteDelta.z
                >WholeSiteDragThresholdMeters*WholeSiteDragThresholdMeters;
        }
    }
    if(message==WM_LBUTTONUP&&draggingWholeSiteButtonHeld) {
        draggingWholeSiteButtonHeld=false;
        const auto& snapshot=ReadSnapshot();if(snapshot.cursorValid) {
            dragWholeSiteCursor=snapshot.cursor;
            dragWholeSiteDelta={dragWholeSiteCursor.x-dragWholeSiteStart.x,0.0f,dragWholeSiteCursor.z-dragWholeSiteStart.z};
            draggingWholeSiteMoved=dragWholeSiteDelta.x*dragWholeSiteDelta.x+dragWholeSiteDelta.z*dragWholeSiteDelta.z
                >WholeSiteDragThresholdMeters*WholeSiteDragThresholdMeters;
        }
        if(draggingWholeSiteMoved&&snapshot.siteEditorOpen&&(snapshot.creatingSite||snapshot.editingSiteId)) {
            SendWholeSiteMove(snapshot.creatingSite?0:snapshot.editingSiteId,dragWholeSiteDelta);
            dragWholeSiteCommitPending=true;dragWholeSiteReleasedAt=GetTickCount64();
        } else {draggingWholeSiteMoved=false;dragWholeSiteCommitPending=false;}
    }
    if(message==WM_LBUTTONUP&&draggingSitePointButtonHeld&&draggingSitePoint<MaxSitePoints) {
        draggingSitePointButtonHeld=false;
        const auto& snapshot=ReadSnapshot();if(snapshot.cursorValid)dragSitePoint=snapshot.cursor;
        if(SitePointMoveAllowed(snapshot)&&GetTickCount64()>=dragSitePointArmedAt&&draggingSitePointMoved&&(snapshot.editingSiteId||snapshot.creatingSite)) {
            SendSitePointCommand(Action::MoveSitePoint,snapshot.editingSiteId,draggingSitePoint,dragSitePoint);
            if(snapshot.siteEditorOpen&&draggingSitePoint<snapshot.editorPlan.pointCount) {
                Plan livePlan{};
                if(BuildDraggedSitePlan(snapshot.editorPlan,draggingSitePoint,dragSitePoint,&livePlan))
                    SetInteractiveSitePreview(snapshot.creatingSite?0:snapshot.editingSiteId,&livePlan);
            }
            dragSitePointCommitPending=true;dragSitePointReleasedAt=GetTickCount64();
        } else {
            draggingSitePoint=static_cast<unsigned>(MaxSitePoints);draggingSitePointMoved=false;
            dragSitePointArmedAt=0;dragSitePointCommitPending=false;
            if(!SitePointMoveAllowed(snapshot))SetInteractiveSitePreview(0,nullptr);
        }
    }
    if(message==WM_LBUTTONDOWN&&!popupRectValid&&!launcherOrWarningHit&&!nativeUiOccluded&&editorRectValid&&!editorWasDragged.load()&&GetForegroundWindow()==gameWindow) {
        const auto& snapshot=ReadSnapshot();
        if(snapshot.siteEditorOpen&&!snapshot.creatingSite&&snapshot.mode==PickMode::None) {
            const bool insidePanel=(panelRectValid&&Hit(panelRect,lParam))||(settingsRectValid&&Hit(settingsRect,lParam))||(popupRectValid&&Hit(popupRect,lParam));
            const bool insideEditor=Hit(editorRect,lParam)||DimensionsUiHit(lParam);
        if(!insidePanel&&!insideEditor&&handleIndex>=MaxSitePoints&&!edgeInsertHandled
            &&!draggingSitePointButtonHeld&&!CursorOnEditingSite(snapshot))Send(Action::CloseSiteEditor);
        }
    }
    const bool mapPick = mapPickCapture && !nativeUiOccluded && !over && WorldHit(lParam);
    const bool leftOwned = popupRectValid || mouseCapture || leftRelease || over || mapPick;
    const bool leftClickMessage=message==WM_LBUTTONDOWN||message==WM_LBUTTONDBLCLK;
#if defined(EARTHWORKS_DEVELOPER_UI)
    if(BoundaryDebugEnabled()&&leftClickMessage&&drawingNewSite&&host&&host->log) {
        EW_DEBUG_LOG("earthworks draw-click route x=%d y=%d mapCapture=%d nativeUi=%d uiRects=%u cursorDrawsIgnored=%u uiHit=%d uiBounds=%.1f,%.1f,%.1f,%.1f over=%d world=%d mapPick=%d owned=%d foreground=%d cursorValid=%d points=%u",
            GET_X_LPARAM(lParam),GET_Y_LPARAM(lParam),static_cast<int>(mapPickCapture.load()),static_cast<int>(nativeUiOccluded),
            nativeUiInfo.rectCount,nativeUiInfo.cursorDrawsIgnored,nativeUiInfo.hitIndex,nativeUiInfo.left,nativeUiInfo.top,nativeUiInfo.right,nativeUiInfo.bottom,
            static_cast<int>(over),static_cast<int>(WorldHit(lParam)),static_cast<int>(mapPick),static_cast<int>(leftOwned),
            static_cast<int>(GetForegroundWindow()==gameWindow),static_cast<int>(inputSnapshot.cursorValid),inputSnapshot.plan.pointCount);
    }
#endif
    if (leftClickMessage && leftOwned) {
        leftRelease = true;
        if (mapPick && GetForegroundWindow() == gameWindow&&handleIndex>=MaxSitePoints) SendPickCommand(Action::Pick,inputSnapshot);
    }
    if (message == WM_LBUTTONUP) leftRelease = false;
    const bool otherMouse = message == WM_RBUTTONDOWN || message == WM_RBUTTONUP || message == WM_RBUTTONDBLCLK
        || message == WM_MBUTTONDOWN || message == WM_MBUTTONUP;
    const bool keyboardMessage=message==WM_KEYDOWN||message==WM_KEYUP||message==WM_CHAR||message==WM_SYSKEYDOWN
        ||message==WM_SYSKEYUP||message==WM_SYSCHAR||message==WM_DEADCHAR||message==WM_SYSDEADCHAR
        ||message==WM_UNICHAR||message==WM_IME_STARTCOMPOSITION||message==WM_IME_COMPOSITION||message==WM_IME_ENDCOMPOSITION;
    const bool suppressTypedShortcut=keyboardMessage&&keyboardCapture&&!KeyboardShortcutPassesThrough(message,wParam);
    const bool swallow = (leftMessage && leftOwned) || (otherMouse && mouseCapture) || wheelOverEarthworksTable || rotationWheelOwned || suppressTypedShortcut || escapeMessage;
    ImGui::SetCurrentContext(previous);
    if (swallow) return TRUE;
    if(message==WM_MOUSEMOVE) {
        const LRESULT result=CallWindowProcW(originalWndProc,window,message,wParam,lParam);
        const bool overPanel=CursorOverEarthworksUi(lParam);
        if(overPanel) {
            if(HCURSOR cursor=GetCursor())cursorToRestore=cursor;
            SetCursor(nullptr);systemCursorHiddenForPanel=true;
        } else if(systemCursorHiddenForPanel) {
            if(GetCursor()==nullptr&&cursorToRestore)SetCursor(cursorToRestore);
            systemCursorHiddenForPanel=false;cursorToRestore=nullptr;
        }
        return result;
    }
    if(message==WM_SETCURSOR) {
        const LRESULT result=CallWindowProcW(originalWndProc,window,message,wParam,lParam);
        POINT point{};
        if(GetCursorPos(&point)&&ScreenToClient(window,&point)
            &&CursorOverEarthworksUi(MAKELPARAM(point.x,point.y))) {
            if(HCURSOR cursor=GetCursor())cursorToRestore=cursor;
            SetCursor(nullptr);systemCursorHiddenForPanel=true;return TRUE;
        }
        systemCursorHiddenForPanel=false;cursorToRestore=nullptr;
        return result;
    }
    return CallWindowProcW(originalWndProc,window,message,wParam,lParam);
}
bool Project(const Snapshot& s,Point p,ImVec2* out)
{
    float eye[3]{}; float clip[4]{};
    for (int i=0; i<3; ++i) eye[i] = p.x*s.view[i]+p.y*s.view[4+i]+p.z*s.view[8+i]+s.view[12+i];
    for (int i=0; i<4; ++i) clip[i] = eye[0]*s.projection[i]+eye[1]*s.projection[4+i]+eye[2]*s.projection[8+i]+s.projection[12+i];
    if (!std::isfinite(clip[3]) || clip[3]<0.01f) return false;
    const auto size = ImGui::GetIO().DisplaySize;
    *out = {(clip[0]/clip[3]+1)*0.5f*size.x,(1-clip[1]/clip[3])*0.5f*size.y};
    return std::isfinite(out->x) && std::isfinite(out->y) && std::abs(out->x)<1e6f && std::abs(out->y)<1e6f;
}
void Line(const Snapshot& s,Point a,Point b,ImU32 color,float thickness=1)
{
    if(previewLinesUnderlay) return;
    ImVec2 p,q;
    if (Project(s,a,&p) && Project(s,b,&q)) ImGui::GetBackgroundDrawList()->AddLine(p,q,color,thickness);
}
void Shade(const Snapshot& s,const Point* triangle,const float* depth,float sign,ImU32 color)
{
    if(gameUnderlayInstalled)return;
    Point clipped[6]{}; int count=0;
    for (int i=0; i<3; ++i) {
        const int j=(i+1)%3;
        const float a=depth[i]*sign,b=depth[j]*sign;
        if (a>=0) clipped[count++]=triangle[i];
        if ((a>0 && b<0) || (a<0 && b>0)) {
            const float t=a/(a-b);
            clipped[count++]={triangle[i].x+t*(triangle[j].x-triangle[i].x),triangle[i].y,triangle[i].z+t*(triangle[j].z-triangle[i].z)};
        }
    }
    if (count<3) return;
    ImVec2 screen[6]{};
    for (int i=0; i<count; ++i) if (!Project(s,clipped[i],&screen[i])) return;
    ImGui::GetBackgroundDrawList()->AddConvexPolyFilled(screen,count,(color & 0x00FFFFFFu) | (55u<<24));
}
void DrawCustomCrown(const Snapshot& s,const Plan& p)
{
    if(!p.customSlopes)return;
    const auto& m=*p.customSlopes;
    for(const auto& piece:m.crownPieces)for(size_t i=0;i<piece.size();++i){
        const auto a=piece[i],b=piece[(i+1)%piece.size()],mid=(a+b)*0.5;
        bool seam=false;
        for(const auto& side:m.sides)if(custom_slopes::CrownSeam(m,side,mid)){seam=true;break;}
        if(seam)Line(s,{static_cast<float>(a.x),static_cast<float>(m.crown.At(a)),static_cast<float>(a.z)},
            {static_cast<float>(b.x),static_cast<float>(m.crown.At(b)),static_cast<float>(b.z)},IM_COL32(110,235,180,255),3.0f);
    }
}
void DrawQueuedWireframe(const Snapshot& s,const Plan& p)
{
    if(p.pointCount<2) return;
    const ImU32 gray=HighContrastColors()?IM_COL32(255,174,0,230):IM_COL32(175,180,190,210);
    if(p.complete)for(int z=0;z<GridSide;++z) for(int x=0;x<GridSide;++x) {
        const auto a=p.Vertex(x,z,true,s.terrainCellSize);
        if(x<GridCells) {const auto b=p.Vertex(x+1,z,true,s.terrainCellSize);if(p.Contains((a.x+b.x)*0.5f,(a.z+b.z)*0.5f))Line(s,a,b,gray,1.5f);}
        if(z<GridCells) {const auto b=p.Vertex(x,z+1,true,s.terrainCellSize);if(p.Contains((a.x+b.x)*0.5f,(a.z+b.z)*0.5f))Line(s,a,b,gray,1.5f);}
    }
    DrawCustomCrown(s,p);
    const unsigned edgeCount=p.complete?p.pointCount:p.pointCount-1;
    for(unsigned i=0;i<edgeCount;++i) {
        const auto& a=p.points[i];const auto& b=p.points[(i+1)%p.pointCount];
        Line(s,a,b,HighContrastColors()?IM_COL32(194,75,0,245):IM_COL32(205,210,220,235),2.5f);
    }
}
template<class Shape>
void DrawQueuedOutline(const Snapshot& s,const Shape& p,ImU32 color)
{
    if(p.pointCount<2)return;
    for(unsigned i=0;i<p.pointCount;++i)Line(s,p.points[i],p.points[(i+1)%p.pointCount],color,2.5f);
}
void DrawSitePointHandles(const Snapshot& s,const Plan& p)
{
    if(!s.siteEditorOpen)return;
    for(unsigned i=0;i<p.pointCount&&siteHandleRectCount<MaxSitePoints;++i) {
        ImVec2 screen{};if(!Project(s,p.points[i],&screen))continue;
        const RECT candidate{static_cast<LONG>(screen.x-SitePointHitRadiusPixels),static_cast<LONG>(screen.y-SitePointHitRadiusPixels),
            static_cast<LONG>(screen.x+SitePointHitRadiusPixels),static_cast<LONG>(screen.y+SitePointHitRadiusPixels)};
        const auto overlaps=[](const RECT& a,const RECT& b){return a.left<b.right&&a.right>b.left&&a.top<b.bottom&&a.bottom>b.top;};
        if((panelRectValid&&overlaps(candidate,panelRect))||(editorRectValid&&overlaps(candidate,editorRect))||(dimensionsRectValid&&overlaps(candidate,dimensionsRect))||(dimensionsPopupRectValid&&overlaps(candidate,dimensionsPopupRect))||(blueprintRectValid&&overlaps(candidate,blueprintRect))||(sectionRectValid&&overlaps(candidate,sectionRect)))continue;
        siteHandleRects[siteHandleRectCount]=candidate;
        siteHandlePointIndices[siteHandleRectCount++]=i;
    }
}
unsigned SitePointHandleAt(float x,float y)
{
    unsigned nearest=MaxSitePoints;
    float nearestDistanceSquared=SitePointHitRadiusPixels*SitePointHitRadiusPixels;
    for(unsigned i=0;i<siteHandleRectCount;++i) {
        const RECT& rect=siteHandleRects[i];
        if(x<rect.left||x>=rect.right||y<rect.top||y>=rect.bottom)continue;
        const float centerX=(rect.left+rect.right)*0.5f,centerY=(rect.top+rect.bottom)*0.5f;
        const float dx=x-centerX,dy=y-centerY,distanceSquared=dx*dx+dy*dy;
        if(distanceSquared<=nearestDistanceSquared) {
            nearestDistanceSquared=distanceSquared;nearest=siteHandlePointIndices[i];
        }
    }
    return nearest;
}
unsigned HoveredSiteMapPoint(const Snapshot& s)
{
    if(!s.siteEditorOpen||!s.cameraValid)return MaxSitePoints;
    const ImVec2 mouse=ImGui::GetIO().MousePos;
    if(!std::isfinite(mouse.x)||!std::isfinite(mouse.y)||mouse.x<0.0f||mouse.y<0.0f
        ||(panelRectValid&&mouse.x>=panelRect.left&&mouse.x<panelRect.right&&mouse.y>=panelRect.top&&mouse.y<panelRect.bottom)
        ||(settingsRectValid&&mouse.x>=settingsRect.left&&mouse.x<settingsRect.right&&mouse.y>=settingsRect.top&&mouse.y<settingsRect.bottom)
        ||(editorRectValid&&mouse.x>=editorRect.left&&mouse.x<editorRect.right&&mouse.y>=editorRect.top&&mouse.y<editorRect.bottom)
        ||DimensionsUiHit(MAKELPARAM(static_cast<int>(mouse.x),static_cast<int>(mouse.y)))
        ||(popupRectValid&&mouse.x>=popupRect.left&&mouse.x<popupRect.right&&mouse.y>=popupRect.top&&mouse.y<popupRect.bottom)
        ||(warningRectValid&&mouse.x>=warningRect.left&&mouse.x<warningRect.right&&mouse.y>=warningRect.top&&mouse.y<warningRect.bottom)
        ||NativeUiOccludes(mouse.x,mouse.y))return MaxSitePoints;
    return SitePointHandleAt(mouse.x,mouse.y);
}
void DrawSiteEdgeInsertionPreview(const Snapshot& s)
{
    const auto& mouse=ImGui::GetIO().MousePos;
    SiteEdgePreview edge{};
    if(!std::isfinite(mouse.x)||!std::isfinite(mouse.y)||std::abs(mouse.x)>32767.0f||std::abs(mouse.y)>32767.0f||DimensionsUiHit(MAKELPARAM(static_cast<int>(mouse.x),static_cast<int>(mouse.y)))||!FindSiteEdgeAtScreen(s,mouse.x,mouse.y,&edge))return;
    auto* draw=ImGui::GetForegroundDrawList();
    draw->AddCircleFilled(edge.screen,9.0f,HighContrastColors()?IM_COL32(255,225,90,235):IM_COL32(115,120,125,150),16);
    draw->AddCircle(edge.screen,9.0f,HighContrastColors()?IM_COL32(190,70,0,255):IM_COL32(60,65,70,190),16,1.5f);
    draw->AddLine({edge.screen.x-3.5f,edge.screen.y},{edge.screen.x+3.5f,edge.screen.y},HighContrastColors()?IM_COL32(190,70,0,255):IM_COL32(45,50,55,210),1.5f);
    draw->AddLine({edge.screen.x,edge.screen.y-3.5f},{edge.screen.x,edge.screen.y+3.5f},HighContrastColors()?IM_COL32(190,70,0,255):IM_COL32(45,50,55,210),1.5f);
}
bool BuildDraggedSitePlan(const Plan& source,unsigned pointIndex,Point cursor,Plan* output)
{
    if(!output||pointIndex>=source.pointCount)return false;
    *output=source;
    const Plan original=source;
    output->points[pointIndex].x=cursor.x;output->points[pointIndex].z=cursor.z;
    if(source.customSlopes)output->points[pointIndex].y=static_cast<float>(source.customSlopes->crown.At({cursor.x,cursor.z}));
    output->RefreshBounds();
    if(output->complete) {
        for(int z=0;z<GridSide;++z)for(int x=0;x<GridSide;++x) {
            const float worldX=output->MinX()+output->Width()*static_cast<float>(x)/GridCells;
            const float worldZ=output->MinZ()+output->Depth()*static_cast<float>(z)/GridCells;
            float ground=0;
            if(original.GroundAt(worldX,worldZ,&ground))output->ground[static_cast<size_t>(z*GridSide+x)]=ground;
        }
        output->RefreshBounds();
    }
    return custom_slopes::Rebuild(*output)==custom_slopes::Status::Ok;
}
bool BuildTranslatedSitePlan(const Plan& source,Point delta,Plan* output)
{
    if(!output||!source.complete||!source.pointCount)return false;
    *output=source;
    for(unsigned i=0;i<output->pointCount;++i){output->points[i].x+=delta.x;output->points[i].z+=delta.z;}
    output->RefreshBounds();
    // Shift the sampled ground grid with the footprint for a stable live
    // preview. Runtime validation resamples the destination terrain on release.
    const Plan original=source;
    for(int z=0;z<GridSide;++z)for(int x=0;x<GridSide;++x) {
        const float worldX=output->MinX()+output->Width()*static_cast<float>(x)/GridCells;
        const float worldZ=output->MinZ()+output->Depth()*static_cast<float>(z)/GridCells;
        float ground=0;
        if(original.GroundAt(worldX-delta.x,worldZ-delta.z,&ground))output->ground[static_cast<size_t>(z*GridSide+x)]=ground;
    }
    output->RefreshBounds();
    return custom_slopes::Rebuild(*output)==custom_slopes::Status::Ok;
}
void DrawSlopeLabels(const Snapshot& s,const Plan& plan)
{
    if(!showSlopeOnGrid||(!panelOpen&&!s.siteEditorOpen)||plan.pointCount>MaxSitePoints)return;
    auto* draw=ImGui::GetBackgroundDrawList();
    const auto display=ImGui::GetIO().DisplaySize;
    std::array<ImVec4,MaxSitePoints> placed{};unsigned placedCount=0;
    for(unsigned i=0;i<plan.pointCount;++i) {
        std::size_t j=0;
        const auto slope=slope_preview::SiteEdgeSlope(plan,i,j);
        if(!slope.valid)continue;
        const auto& a=plan.points[i];const auto& b=plan.points[j];
        const Point midpoint{a.x+(b.x-a.x)*0.5f,a.y+(b.y-a.y)*0.5f,a.z+(b.z-a.z)*0.5f};
        ImVec2 center{};if(!Project(s,midpoint,&center))continue;
        const auto label=slope_preview::EdgeLabel(i,j,slope);
        const auto rise=slope_preview::SignedValue(slope.riseMeters)+localization::Tr(" m");
        const auto size=ImGui::CalcTextSize(label.c_str());
        const auto riseSize=ImGui::CalcTextSize(rise.c_str());
        const float w=std::max(size.x,riseSize.x)+12.0f,h=size.y+riseSize.y+8.0f;
        const ImVec2 lo{center.x-w*0.5f,center.y-h*0.5f},hi{center.x+w*0.5f,center.y+h*0.5f};
        if(lo.x<65.0f||lo.y<85.0f||hi.x>display.x||hi.y>display.y-90.0f)continue;
        if(NativeUiOccludes(center.x,center.y)||NativeUiOccludes(lo.x,lo.y)||NativeUiOccludes(hi.x,lo.y)
            ||NativeUiOccludes(lo.x,hi.y)||NativeUiOccludes(hi.x,hi.y))continue;
        bool overlap=false;
        for(unsigned k=0;k<placedCount;++k) {
            const auto& r=placed[k];
            if(lo.x<r.z+3.0f&&hi.x>r.x-3.0f&&lo.y<r.w+3.0f&&hi.y>r.y-3.0f){overlap=true;break;}
        }
        if(overlap)continue;
        placed[placedCount++]={lo.x,lo.y,hi.x,hi.y};
        const ImU32 color=slope.riseMeters>0.0?IM_COL32(142,240,173,255):
            (slope.riseMeters<0.0?IM_COL32(255,186,118,255):IM_COL32(235,235,235,255));
        draw->AddRectFilled(lo,hi,IM_COL32(20,25,24,235),4.0f);
        draw->AddRect(lo,hi,color,4.0f);
        draw->AddText({center.x-size.x*0.5f,lo.y+3.0f},color,label.c_str());
        draw->AddText({center.x-riseSize.x*0.5f,lo.y+size.y+5.0f},IM_COL32(245,245,245,255),rise.c_str());
    }
}
void DrawPreview(const Snapshot& s)
{
    slopePreviewPlanValid=false;
    siteHandleRectCount=0;
    if (!s.ready || !s.cameraValid) {SetInteractiveSitePreview(0,nullptr);return;}
    const bool editorTerrainVisible=s.siteEditorOpen&&(s.creatingSite||CursorSiteVisible(s,s.editingSiteId));
    Plan liveSitePlan{};const Plan* livePlan=nullptr;uint64_t liveSiteId=0;
    if(editorTerrainVisible&&SitePointMoveAllowed(s)&&draggingSitePointButtonHeld&&draggingSitePoint<MaxSitePoints&&draggingSitePointMoved
        &&draggingSitePoint<s.editorPlan.pointCount) {
        liveSiteId=s.creatingSite?0:s.editingSiteId;
        if(BuildDraggedSitePlan(s.editorPlan,draggingSitePoint,dragSitePoint,&liveSitePlan))livePlan=&liveSitePlan;
    } else if(editorTerrainVisible&&draggingWholeSiteButtonHeld&&draggingWholeSiteMoved) {
        liveSiteId=s.creatingSite?0:s.editingSiteId;
        if(BuildTranslatedSitePlan(s.editorPlan,dragWholeSiteDelta,&liveSitePlan))livePlan=&liveSitePlan;
    } else if(dragWholeSiteCommitPending&&editorTerrainVisible) {
        const auto& first=s.editorPlan.points[0];
        const float expectedX=dragWholeSiteFirstPoint.x+dragWholeSiteDelta.x,expectedZ=dragWholeSiteFirstPoint.z+dragWholeSiteDelta.z;
        if(std::abs(first.x-expectedX)<=0.5f&&std::abs(first.z-expectedZ)<=0.5f
            ||GetTickCount64()-dragWholeSiteReleasedAt>=SitePointPreviewCommitGraceMs) {
            dragWholeSiteCommitPending=false;draggingWholeSiteMoved=false;dragWholeSiteDelta={};
        } else {
            liveSiteId=s.creatingSite?0:s.editingSiteId;
            if(BuildTranslatedSitePlan(s.editorPlan,dragWholeSiteDelta,&liveSitePlan))livePlan=&liveSitePlan;
        }
    }
    if(!livePlan&&SitePointMoveAllowed(s)&&dragSitePointCommitPending&&editorTerrainVisible&&draggingSitePoint<s.editorPlan.pointCount) {
        const auto& point=s.editorPlan.points[draggingSitePoint];
        const float dx=point.x-dragSitePoint.x,dz=point.z-dragSitePoint.z;
        if(dx*dx+dz*dz<=0.25f||GetTickCount64()-dragSitePointReleasedAt>=SitePointPreviewCommitGraceMs) {
            draggingSitePoint=static_cast<unsigned>(MaxSitePoints);draggingSitePointMoved=false;
            dragSitePointArmedAt=0;dragSitePointCommitPending=false;
        } else {
            liveSiteId=s.creatingSite?0:s.editingSiteId;
            if(BuildDraggedSitePlan(s.editorPlan,draggingSitePoint,dragSitePoint,&liveSitePlan))livePlan=&liveSitePlan;
        }
    }
    SetInteractiveSitePreview(livePlan?liveSiteId:0,livePlan);
    for(size_t i=0;i<s.projectCount;++i) {
        const auto& project=s.projects[i];
        if(!project.visible)continue;
        if(project.status==ProjectStatus::Queued||project.status==ProjectStatus::Running
            ||project.status==ProjectStatus::Waiting||project.status==ProjectStatus::Paused) {
            if(project.id==s.editingSiteId)DrawQueuedWireframe(s,livePlan&&liveSiteId==project.id?*livePlan:s.queuedPlan);
            else DrawQueuedOutline(s,project.outline,HighContrastColors()?IM_COL32(255,174,0,230):IM_COL32(175,180,190,205));
        } else if(project.status==ProjectStatus::Completed)
            DrawQueuedOutline(s,project.outline,HighContrastColors()?IM_COL32(255,220,40,245):IM_COL32(100,190,155,190));
    }
    if(editorTerrainVisible) {
        const auto& editorPlan=livePlan?*livePlan:s.editorPlan;
        slopePreviewPlan=editorPlan;
        slopePreviewPlanValid=true;
        DrawSitePointHandles(s,editorPlan);
        DrawSiteEdgeInsertionPreview(s);
    }
    if(s.creatingSite&&!s.siteEditorOpen)return;
    const auto& p=livePlan&&liveSiteId==0?*livePlan:s.plan;
    if (!p.first) return;
    if (!p.complete) {
        ImVec2 first;
        for(unsigned i=0;i<p.pointCount;++i) {
            ImVec2 screen{};if(Project(s,p.points[i],&screen))ImGui::GetBackgroundDrawList()->AddCircleFilled(screen,4.5f,HighContrastColors()?IM_COL32(255,105,0,255):IM_COL32(255,235,135,235),12);
            if(i+1<p.pointCount)Line(s,p.points[i],p.points[i+1],FillWireColor(),2.0f);
        }
        if(s.siteEditorOpen&&s.cursorValid&&s.mode==PickMode::DrawSite&&p.pointCount) {
            const Point drawingCursor=SiteDrawingCursor(s);
            if(s.shapeMode!=SiteShapeMode::FreeDraw&&p.pointCount==1) {
                Point corners[4]{};BuildTwoCornerShape(p.points[0],drawingCursor,s.shapeMode,corners);
                for(unsigned i=0;i<4;++i)Line(s,corners[i],corners[(i+1)%4],FillWireColor(),2.0f);
            } else Line(s,p.points[p.pointCount-1],drawingCursor,FillWireColor(),2.0f);
        }
        return;
    }
    for (int z=0; z<GridCells; ++z) for (int x=0; x<GridCells; ++x) {
        const Point ground[]={p.Vertex(x,z,false),p.Vertex(x+1,z,false),p.Vertex(x+1,z+1,false),p.Vertex(x,z+1,false)};
        if(!p.Contains((ground[0].x+ground[2].x)*0.5f,(ground[0].z+ground[2].z)*0.5f))continue;
        Point proposed[4];float d[4];bool valid=true;
        for(unsigned i=0;i<4;++i) {valid=p.BlendedTargetAt(ground[i].x,ground[i].z,s.terrainCellSize,&proposed[i].y)&&valid;d[i]=proposed[i].y-ground[i].y;}
        if(!valid)continue;
        for(auto& point:proposed)point.x=ground[&point-proposed].x,point.z=ground[&point-proposed].z;
        for (int t=0; t<2; ++t) {
            const Point tri[]={proposed[0],proposed[t+1],proposed[t+2]};
            const float depths[]={d[0],d[t+1],d[t+2]};
            Shade(s,tri,depths,1,FillWireColor()); Shade(s,tri,depths,-1,CutWireColor());
        }
    }
    for (int z=0; z<GridSide; ++z) for (int x=0; x<GridSide; ++x) {
        const auto a=p.Vertex(x,z,true,s.terrainCellSize); const auto ground=p.Vertex(x,z,false);
        float targetHeight=0;const ImU32 color=p.BlendedTargetAt(a.x,a.z,s.terrainCellSize,&targetHeight)&&targetHeight>=ground.y ? FillWireColor():CutWireColor();
        if (x<GridCells) {const auto b=p.Vertex(x+1,z,true,s.terrainCellSize);if(p.Contains((a.x+b.x)*0.5f,(a.z+b.z)*0.5f))Line(s,a,b,color);}
        if (z<GridCells) {const auto b=p.Vertex(x,z+1,true,s.terrainCellSize);if(p.Contains((a.x+b.x)*0.5f,(a.z+b.z)*0.5f))Line(s,a,b,color);}
    }
    DrawCustomCrown(s,p);
    DrawQueuedOutline(s,p,HighContrastColors()?IM_COL32(255,245,120,255):IM_COL32(245,250,255,255));
}
bool CursorOnVisibleSite(const Snapshot& s)
{
    if(!s.cursorValid)return false;
    for(size_t i=0;i<s.projectCount;++i) {
        const auto& site=s.projects[i];
        if(site.visible&&site.outline.Contains(s.cursor.x,s.cursor.z))return true;
    }
    return false;
}
bool CursorOnEditingSite(const Snapshot& s)
{
    if(!s.cursorValid||!s.editingSiteId)return false;
    for(size_t i=0;i<s.projectCount;++i) {
        const auto& site=s.projects[i];
        if(site.id==s.editingSiteId&&site.visible)
            return site.outline.Contains(s.cursor.x,s.cursor.z);
    }
    return false;
}
void DrawSiteEditor(const Snapshot& s,ImVec2 display);
void DrawDimensionsEditor(const Snapshot& s,ImVec2 display);
void DrawPanelPaper(bool headerOnly);
void DrawSiteEditorPaper(ImVec2 pos,ImVec2 size,bool headerOnly);
void DrawTerrainMismatchWarning(const Snapshot& s,ImVec2 display)
{
    const float width=std::min(440.0f,std::max(160.0f,display.x-20.0f));
    ImGui::SetNextWindowPos({display.x*0.5f,display.y*0.5f},ImGuiCond_Always,{0.5f,0.5f});
    ImGui::SetNextWindowSize({width,0.0f},ImGuiCond_Always);
    if (ImGui::Begin(localization::Label("Earthworks | Terrain changed").c_str(),nullptr,ImGuiWindowFlags_AlwaysAutoResize|
        ImGuiWindowFlags_NoMove|ImGuiWindowFlags_NoCollapse|ImGuiWindowFlags_NoSavedSettings)) {
        ImGui::TextWrapped("%s",localization::Tr("This save's terrain changed since the last time Earthworks was active. Load the saved Sites and pause active work for review, or remove all old Earthworks data from this save."));
        if (s.terrainMismatchDiscardFailed)
            ImGui::TextWrapped("%s",localization::Tr("Could not remove the saved Earthworks data. Try again or load the Sites."));
        ImGui::Spacing();
        if (ImGui::Button(localization::Label("Load Sites anyway").c_str())) Send(Action::LoadMismatchedSites);
        if(ImGui::GetItemRectMax().x+ImGui::GetStyle().ItemSpacing.x+ImGui::CalcTextSize(localization::Tr("Discard old Earthworks data")).x+2.0f*ImGui::GetStyle().FramePadding.x<=ImGui::GetWindowPos().x+width-ImGui::GetStyle().WindowPadding.x)ImGui::SameLine();
        if (ImGui::Button(localization::Label("Discard old Earthworks data").c_str())) Send(Action::DiscardMismatchedSites);
        RememberRect(&warningRect);
        warningRectValid=true;
    }
    ImGui::End();
}

void DrawExtenderNotice(ImVec2 display)
{
    const float width=std::min(530.0f,std::max(160.0f,display.x-20.0f));
    ImGui::SetNextWindowPos({display.x*0.5f,display.y*0.5f},ImGuiCond_Always,{0.5f,0.5f});
    ImGui::SetNextWindowSize({width,0.0f},ImGuiCond_Always);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,{16.0f,14.0f});
    ImGui::PushStyleColor(ImGuiCol_TitleBgActive,ImGui::GetStyleColorVec4(ImGuiCol_TitleBg));
    ImGui::PushStyleColor(ImGuiCol_Text,{1,1,1,1});
    const bool draw=ImGui::Begin(localization::Label("Earthworks | Terrain tools").c_str(),&extenderNotice.visible,
        ImGuiWindowFlags_AlwaysAutoResize|ImGuiWindowFlags_NoMove|ImGuiWindowFlags_NoCollapse|ImGuiWindowFlags_NoSavedSettings);
    ImGui::PopStyleColor(2);
    ImGui::PopStyleVar();
    if(draw) {
        ImGui::TextWrapped("%s",localization::Tr("terrainTools.extenderUnavailable"));
        ImGui::Spacing();
        ImGui::SetCursorPosX((width-110.0f)*0.5f);
        if(ImGui::Button(localization::Label("OK").c_str(),{110.0f,34.0f}))extenderNotice.visible=false;
        RememberRect(&warningRect);
        warningRectValid=true;
    }
    ImGui::End();
}

void DrawFacilityAssignmentWarning(const Snapshot& s,ImVec2 display)
{
    if(!s.ready||!s.facilityAssignmentWarning)return;
    const float warningWidth=std::min(560.0f,std::max(160.0f,display.x-16.0f));
    const float warningTextHeight=ImGui::CalcTextSize(localization::Tr("Warning: Error loading Earthworks assignments, please re-check your assigned facilities to projects"),nullptr,false,warningWidth-36.0f).y;
    const ImVec2 size{warningWidth,std::max(184.0f,58.0f+warningTextHeight+64.0f)};
    ImGui::SetNextWindowPos({std::max(8.0f,(display.x-size.x)*0.5f),std::max(8.0f,(display.y-size.y)*0.5f)},ImGuiCond_Always);
    ImGui::SetNextWindowSize(size,ImGuiCond_Always);
    ImGui::PushStyleColor(ImGuiCol_WindowBg,{0,0,0,0});
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize,0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,{18.0f,54.0f});
    ImGui::Begin("##EarthworksAssignmentWarning",nullptr,ImGuiWindowFlags_NoTitleBar|ImGuiWindowFlags_NoResize|ImGuiWindowFlags_NoMove|ImGuiWindowFlags_NoSavedSettings|ImGuiWindowFlags_NoScrollbar);
    ImGui::PopStyleVar(2);
    ImGui::PopStyleColor();
    const auto pos=ImGui::GetWindowPos();
    const auto windowSize=ImGui::GetWindowSize();
    DrawPanelPaper(false);
    auto* draw=ImGui::GetWindowDrawList();
    draw->AddRectFilled(pos,{pos.x+windowSize.x,pos.y+46.0f},IM_COL32(150,60,55,255),12.0f,ImDrawFlags_RoundCornersTop);
    draw->AddText({pos.x+16.0f,pos.y+15.0f},IM_COL32(255,255,255,255),localization::Tr("Earthworks | Warning"));
    ImGui::SetCursorScreenPos({pos.x+windowSize.x-48.0f,pos.y+8.0f});
    ImGui::PushStyleColor(ImGuiCol_Text,{1,1,1,1});
    ImGui::PushStyleColor(ImGuiCol_Button,{0,0,0,0});
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered,{0.70f,0.31f,0.29f,1});
    ImGui::PushStyleColor(ImGuiCol_ButtonActive,{0.42f,0.14f,0.13f,1});
    if(ImGui::Button("X##CloseAssignmentWarning",{30.0f,30.0f}))Send(Action::DismissFacilityWarning);
    ImGui::PopStyleColor(4);
    ImGui::SetCursorScreenPos({pos.x+18.0f,pos.y+58.0f});
    ImGui::PushTextWrapPos(windowSize.x-18.0f);
    ImGui::TextUnformatted(localization::Tr("Warning: Error loading Earthworks assignments, please re-check your assigned facilities to projects"));
    ImGui::PopTextWrapPos();
    const ImVec2 okSize{110.0f,34.0f};
    ImGui::SetCursorScreenPos({pos.x+(windowSize.x-okSize.x)*0.5f,pos.y+windowSize.y-54.0f});
    if(ImGui::Button(localization::Label("OK").c_str(),okSize))Send(Action::RemoveUnresolvedFacilityAssignments);
    RememberRect(&warningRect);warningRectValid=true;
    ImGui::End();
}
// Only mutually exclusive choices use the selected palette. Action buttons retain the theme.
float ModeButtonHeight() { return ui_style_metrics::ModeHeight(ImGui::GetFontSize()); }
float ModeLabelWidth(const char* label)
{
    float width=ImGui::CalcTextSize(label,nullptr,true).x;
    if(selectedModeFont){
        ImGui::PushFont(selectedModeFont,0.0f);
        width=std::max(width,ImGui::CalcTextSize(label,nullptr,true).x);
        ImGui::PopFont();
    }
    return width+2.0f*ImGui::GetStyle().FramePadding.x;
}
bool SelectedModeButton(const char* label,bool selected,ImVec2 size={0,0})
{
    const bool disabled=(ImGui::GetCurrentContext()->CurrentItemFlags&ImGuiItemFlags_Disabled)!=0;
    const bool emphasize=selected&&!disabled&&selectedModeFont;
    if(disabled){
        ImGui::PushStyleColor(ImGuiCol_Text,{0.43f,0.36f,0.28f,1});
        ImGui::PushStyleColor(ImGuiCol_Button,{0.68f,0.68f,0.68f,1});
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered,{0.68f,0.68f,0.68f,1});
        ImGui::PushStyleColor(ImGuiCol_ButtonActive,{0.68f,0.68f,0.68f,1});
    } else if(selected){
        ImGui::PushStyleColor(ImGuiCol_Text,{1,1,1,1});
        ImGui::PushStyleColor(ImGuiCol_Button,{160/255.0f,68/255.0f,57/255.0f,1});
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered,{174/255.0f,79/255.0f,68/255.0f,1});
        ImGui::PushStyleColor(ImGuiCol_ButtonActive,{137/255.0f,54/255.0f,47/255.0f,1});
    } else {
        ImGui::PushStyleColor(ImGuiCol_Text,{73/255.0f,62/255.0f,49/255.0f,1});
        ImGui::PushStyleColor(ImGuiCol_Button,{194/255.0f,166/255.0f,125/255.0f,1});
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered,{208/255.0f,181/255.0f,141/255.0f,1});
        ImGui::PushStyleColor(ImGuiCol_ButtonActive,{183/255.0f,153/255.0f,114/255.0f,1});
    }
    ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize,0.0f);
    if(emphasize)ImGui::PushFont(selectedModeFont,0.0f);
    size.y=ModeButtonHeight();
    const bool clicked=ImGui::Button(label,size);
    if(emphasize)ImGui::PopFont();
    ImGui::PopStyleVar();ImGui::PopStyleColor(4);
    return clicked;
}
float LocalizedButtonWidth(const char* key)
{
    return ImGui::CalcTextSize(localization::Tr(key),nullptr,true).x+2.0f*ImGui::GetStyle().FramePadding.x;
}
// One presentation-only layout for mutually exclusive buttons. Extra width reserves
// adjacent help icons, not a clickable part of the button.
struct ModeButtonRow {
    mode_button_layout::Layout layout;
    float extra=0.0f;
    void Next(int index) const { if(index%layout.columns)ImGui::SameLine(0.0f,ui_style_metrics::ModeGap); }
    ImVec2 Size() const { return {std::max(1.0f,layout.width-extra),0.0f}; }
};
ModeButtonRow EqualModeButtons(std::initializer_list<const char*> keys,float extra=0.0f)
{
    float minimum=0.0f;
    for(const auto* key:keys)minimum=std::max(minimum,ModeLabelWidth(localization::Tr(key)));
    return {mode_button_layout::Calculate(ImGui::GetContentRegionAvail().x,ui_style_metrics::ModeGap,minimum+extra,static_cast<int>(keys.size())),extra};
}
void SameLineIfFits(float nextWidth)
{
    const float right=ImGui::GetCursorScreenPos().x+ImGui::GetContentRegionAvail().x;
    if(right-ImGui::GetItemRectMax().x>=nextWidth+ImGui::GetStyle().ItemSpacing.x)ImGui::SameLine();
}
// All precision fields share the target-height arrangement: minus, value, plus.
// These buttons edit the local input only. The existing Apply path owns plan changes.
void PrecisionStepDouble(const char* id,double* value,double step,float preferredWidth,const char* format="%.4f")
{
    const auto layout=ui_style_metrics::PrecisionStepLayout(ImGui::GetContentRegionAvail().x,preferredWidth);
    ImGui::PushID(id);
    ImGui::BeginGroup();
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing,{layout.gap,ImGui::GetStyle().ItemSpacing.y});
    const float height=ImGui::GetFrameHeight();
    const bool minus=ImGui::Button("-##decrease",{layout.button,height});
    ImGui::SameLine();
    ImGui::SetNextItemWidth(layout.input);
    ImGui::InputDouble("##value",value,0.0,0.0,format);
    nameTextEditing|=ImGui::IsItemActive();
    ImGui::SameLine();
    const bool plus=ImGui::Button("+##increase",{layout.button,height});
    if(minus||plus)*value=ui_style_metrics::PrecisionStep(*value,step,plus?1:-1);
    ImGui::PopStyleVar();
    ImGui::EndGroup();
    ImGui::PopID();
}
void PrecisionStepRow(const char* id,const char* label,double* value,double step,float preferredWidth=171.0f,const char* format="%.4f")
{
    PrecisionStepDouble(id,value,step,preferredWidth,format);
    const char* end=ImGui::FindRenderedTextEnd(label);
    SameLineIfFits(ImGui::CalcTextSize(label,end).x);
    ImGui::AlignTextToFramePadding();
    ImGui::TextWrapped("%.*s",static_cast<int>(end-label),label);
}
// Keep each point label and selector together, with the same gap and wrap in both editors.
void PrecisionPointPair(const char* fromKey,const char* toKey,const char* fromId,const char* toId,int* from,int* to)
{
    constexpr float inputWidth=100.0f;
    auto group=[&](const char* key,const char* id,int* value){
        const char* label=localization::Tr(key);
        const char* end=ImGui::FindRenderedTextEnd(label);
        ImGui::BeginGroup();
        ImGui::AlignTextToFramePadding();ImGui::TextUnformatted(label,end);
        ImGui::SameLine(0.0f,ImGui::GetStyle().ItemInnerSpacing.x);
        ImGui::SetNextItemWidth(inputWidth);ImGui::InputInt(id,value,1,1);nameTextEditing|=ImGui::IsItemActive();
        ImGui::EndGroup();
    };
    group(fromKey,fromId,from);
    const float gap=std::max(16.0f,ImGui::GetStyle().ItemSpacing.x);
    const char* toLabel=localization::Tr(toKey);
    const float width=inputWidth+ImGui::CalcTextSize(toLabel,nullptr,true).x+ImGui::GetStyle().ItemInnerSpacing.x;
    const float right=ImGui::GetCursorScreenPos().x+ImGui::GetContentRegionAvail().x;
    if(right-ImGui::GetItemRectMax().x>=width+gap)ImGui::SameLine(0.0f,gap);
    group(toKey,toId,to);
}
void DrawSettingsPanel(ImVec2 display)
{
    if(!panelOpen||!settingsOpen||!panelRectValid) {settingsRectValid=false;return;}
    constexpr float headerHeight=54.0f;
    auto preference=layoutPreferences.settings;
    const auto fit=ui_layout::Fit(preference,display.x,display.y,false,false,ui_layout::SettingsMinimumWidth);
    if(preference.x<0){
        float x=static_cast<float>(panelRect.left)-fit.w-10.0f;
        if(x<12.0f)x=static_cast<float>(panelRect.right)+10.0f;
        preference.x=static_cast<int>(std::clamp(x,12.0f,std::max(12.0f,display.x-fit.w-12.0f)));
    }
    if(preference.y<0)preference.y=panelRect.top;
    const auto window=ui_layout::FitPlacement(preference,display.x,display.y,false,false,placementWindowsMinimized,ui_layout::SettingsMinimumWidth);
    ImGui::SetNextWindowPos({window.x,window.y},ImGuiCond_Always);
    ImGui::SetNextWindowSize({window.w,window.h},ImGuiCond_Always);
    ImGui::PushStyleColor(ImGuiCol_WindowBg,{0,0,0,0});
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize,0.0f);
    bool open=true;
    ImGui::Begin("##EarthworksSettings",&open,ImGuiWindowFlags_NoTitleBar|ImGuiWindowFlags_NoSavedSettings|ImGuiWindowFlags_NoScrollbar|ImGuiWindowFlags_NoResize|ImGuiWindowFlags_NoMove|ImGuiWindowFlags_NoScrollWithMouse);
    ImGui::PopStyleVar();ImGui::PopStyleColor();
    const auto pos=ImGui::GetWindowPos(),size=ImGui::GetWindowSize();
    DrawPanelPaper(placementWindowsMinimized);
    LayoutGrip("##MoveSettings",layoutPreferences.settings,window,display,true,false,settingsMove,size.x-44.0f,false);
    if(!placementWindowsMinimized)LayoutGrip("##ResizeSettings",layoutPreferences.settings,window,display,true,true,settingsResize,0.0f,false,0.0f,550.0f,ui_layout::SettingsMinimumWidth);
    auto* panelDraw=ImGui::GetWindowDrawList();
    panelDraw->AddRectFilled(pos,{pos.x+size.x,pos.y+std::min(headerHeight,size.y)},IM_COL32(150,60,55,255),12.0f,ImDrawFlags_RoundCornersTop);
    panelDraw->AddText({pos.x+11.0f,pos.y+29.5f-ImGui::GetTextLineHeight()*0.5f},IM_COL32(255,255,255,255),localization::Tr("Earthworks | Settings"));
    ImGui::PushStyleColor(ImGuiCol_Text,{1,1,1,1});
    ImGui::PushStyleColor(ImGuiCol_Button,{0.59f,0.235f,0.216f,1});
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered,{0.70f,0.31f,0.29f,1});
    ImGui::PushStyleColor(ImGuiCol_ButtonActive,{0.42f,0.14f,0.13f,1});
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,{0,0});
    ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize,0);
    ImGui::SetCursorScreenPos({pos.x+size.x-36.0f,pos.y+14.5f});
    if(ImGui::Button("X",{30.0f,30.0f}))open=false;
    ImGui::PopStyleVar(2);ImGui::PopStyleColor(4);
    if(placementWindowsMinimized||!open){RememberRect(&settingsRect);settingsRectValid=open;ImGui::End();if(!open)settingsOpen=false;return;}
    ImGui::SetCursorScreenPos({pos.x+12.0f,pos.y+headerHeight+12.0f});
    ImGui::PushStyleColor(ImGuiCol_ChildBg,{0,0,0,0});
    ImGui::BeginChild("##SettingsBody",{0,-18},ImGuiChildFlags_None,ImGuiWindowFlags_None);
    ImGui::PopStyleColor();
    RememberTableRect(&settingsBodyRect,&settingsBodyRectValid,ImGui::GetWindowPos(),ImGui::GetWindowSize());
    ImGui::TextUnformatted(localization::Tr("settings.language"));
    const localization::Language languages[]={localization::Language::German,localization::Language::English,localization::Language::Russian};
    float languageMinimum=0.0f;
    for(const auto choice:languages)languageMinimum=std::max(languageMinimum,ModeLabelWidth(localization::LanguageName(choice)));
    const ModeButtonRow languageRow{mode_button_layout::Calculate(ImGui::GetContentRegionAvail().x,ui_style_metrics::ModeGap,languageMinimum,3)};
    for(int i=0;i<3;++i){
        languageRow.Next(i);
        const auto choice=languages[i];
        ImGui::PushID(i);
        if(SelectedModeButton(localization::LanguageName(choice),localization::CurrentLanguage()==choice,languageRow.Size())&&localization::CurrentLanguage()!=choice){
            localization::SetLanguage(choice);SaveGlobalSettings();
        }
        ImGui::PopID();
    }
    ImGui::Separator();
    ImGui::TextUnformatted(localization::Tr("Site construction speed"));
    float multiplier=ConstructionSpeedMultiplier();
    ImGui::SetNextItemWidth(-1.0f);
    if(ImGui::SliderFloat("##SiteSpeedMultiplier",&multiplier,0.1f,10.0f,"%.1fx"))SetConstructionSpeedMultiplier(multiplier);
    if(ImGui::IsItemDeactivatedAfterEdit())SaveGlobalSettings();
    bool highContrast=HighContrastColors();
    if(ImGui::Checkbox(localization::Label("High contrast colors").c_str(),&highContrast)) {
        SetHighContrastColors(highContrast);SetWinterWireframeMode(highContrast);SaveGlobalSettings();
    }
    ImGui::TextWrapped("%s",localization::Tr("Scales Site work and capacity estimates."));
    ImGui::Separator();
    bool distanceMode=DistanceBasedFacilityContribution();
    if(ImGui::Checkbox(localization::Label("Distance-based facility contribution").c_str(),&distanceMode)) {
        SetDistanceBasedFacilityContribution(distanceMode);SaveGlobalSettings();Send(Action::SettingsChanged);
    }
    ImGui::TextWrapped("%s",localization::Tr("Facilities contribute less when farther from a Site."));
    int closeMetersValue=CloseFacilityDistanceMeters();
    int mediumMetersValue=MediumFacilityDistanceMeters();
    int farMetersValue=FarFacilityDistanceMeters();
    const char* distanceLabels[]={"Close (100%)","Medium (50%)","Far (25%)"};
    float distanceLabelWidth=0.0f;
    for(const auto* label:distanceLabels)distanceLabelWidth=std::max(distanceLabelWidth,ImGui::CalcTextSize(localization::Tr(label)).x);
    auto distanceRow=[&](const char* label,const char* id,const char* infoId,const char* info,int* value) {
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted(localization::Tr(label));
        ImGui::SameLine(distanceLabelWidth+ImGui::GetStyle().ItemSpacing.x);
        ImGui::SetNextItemWidth(std::max(40.0f,ImGui::GetContentRegionAvail().x-68.0f));
        ImGui::InputInt(id,value,0,0);
        settingsDistanceEditing|=ImGui::IsItemActive();
        const bool changed=ImGui::IsItemDeactivatedAfterEdit();
        ImGui::SameLine();ImGui::TextUnformatted(localization::Tr("settings.unit.m"));
        ImGui::SameLine();
        GameIconButton(infoId,nullptr,"i",localization::Tr(info),{22.0f,22.0f});
        if(changed) {
            SetFacilityDistanceThresholds(closeMetersValue,mediumMetersValue,farMetersValue);
            SaveGlobalSettings();Send(Action::SettingsChanged);
        }
    };
    distanceRow("Close (100%)","##FacilityCloseDistance","##FacilityCloseInfo","Within this distance, facilities contribute 100%. Efficiency falls linearly to 50% at Medium.",&closeMetersValue);
    distanceRow("Medium (50%)","##FacilityMediumDistance","##FacilityMediumInfo","At this distance, facilities contribute 50%. Efficiency falls linearly from 100% at Close.",&mediumMetersValue);
    distanceRow("Far (25%)","##FacilityFarDistance","##FacilityFarInfo","At this distance and beyond, facilities contribute 25%. Efficiency falls linearly from 50% at Medium.",&farMetersValue);
    if(ImGui::Button(localization::Label("Reset UI layout").c_str())){layoutPreferences={};++layoutEpoch;CommitLayout();}
    if(ImGui::IsItemHovered())NativeTooltip(localization::Tr("Restore default Projects and Site Editor positions, sizes, and point table dimensions."));
    ImGui::EndChild();
    RememberRect(&settingsRect);settingsRectValid=open;
    ImGui::End();
    if(!open)settingsOpen=false;
}
void DrawLauncher(const Snapshot& snapshot, ImVec2 display)
{
    static ImVec2 dragOrigin{};
    static bool gripHeld = false;
    static bool positionChanged = false;
    launcherRect = {};
    if (terrainTools::menuState==terrainTools::MenuState::Verified ||
        !snapshot.ready || snapshot.terrainMismatchWarning || display.x < 1.0f || display.y < 1.0f) {
        if (positionChanged) SaveGlobalSettings();
        gripHeld = positionChanged = false;
        return;
    }

    const float height = std::min(42.0f, display.y);
    const float gripWidth = std::min(26.0f, display.x * 0.5f);
    const float buttonWidth = std::min(150.0f, display.x - gripWidth);
    const ImVec2 size{buttonWidth + gripWidth, height};
    const ImVec2 maxPosition{display.x - size.x, display.y - size.y};
    const LauncherPosition saved = GetLauncherPosition();
    ImVec2 position{
        std::clamp(saved.x >= 0 ? static_cast<float>(saved.x) : 70.0f, 0.0f, maxPosition.x),
        std::clamp(saved.y >= 0 ? static_cast<float>(saved.y) : display.y - 132.0f, 0.0f, maxPosition.y)
    };
    if (gripHeld && (ImGui::IsMouseDown(ImGuiMouseButton_Left) || ImGui::IsMouseReleased(ImGuiMouseButton_Left))) {
        const ImVec2 delta = ImGui::GetMouseDragDelta(ImGuiMouseButton_Left);
        const ImVec2 moved{
            std::round(std::clamp(dragOrigin.x + delta.x, 0.0f, maxPosition.x)),
            std::round(std::clamp(dragOrigin.y + delta.y, 0.0f, maxPosition.y))
        };
        if (moved.x != position.x || moved.y != position.y) {
            position = moved;
            SetLauncherPosition({static_cast<int>(position.x), static_cast<int>(position.y)});
            positionChanged = true;
        }
    }

    constexpr ImGuiWindowFlags flags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoScrollbar |
        ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoBackground;
    ImGui::SetNextWindowPos(position, ImGuiCond_Always);
    ImGui::SetNextWindowSize(size, ImGuiCond_Always);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {0, 0});
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowMinSize, {0, 0});
    ImGui::Begin("##EarthworksLauncher", nullptr, flags);
    ImGui::BringWindowToDisplayFront(ImGui::GetCurrentWindow());
    const ImVec2 pos = ImGui::GetWindowPos();
    launcherRect = {static_cast<LONG>(pos.x), static_cast<LONG>(pos.y),
        static_cast<LONG>(pos.x + size.x), static_cast<LONG>(pos.y + size.y)};

    ImGui::PushStyleColor(ImGuiCol_Text, {0.20f, 0.14f, 0.09f, 1.0f});
    ImGui::SetCursorPos({0, 0});
    if (ImGui::InvisibleButton("Earthworks", {buttonWidth, height}, ImGuiButtonFlags_EnableNav)) {
        panelOpen = !panelOpen.load();
        leftRelease = true;
        EW_DEBUG_LOG("earthworks  planning panel %s", panelOpen ? "opened" : "closed");
    }
    const auto buttonMin = ImGui::GetItemRectMin();
    const auto buttonMax = ImGui::GetItemRectMax();
    const auto& style = ImGui::GetStyle();
    auto* draw = ImGui::GetWindowDrawList();
    const bool buttonHovered = ImGui::IsItemHovered();
    const auto buttonColor = buttonHovered && ImGui::IsItemActive() ? ImGuiCol_ButtonActive :
        buttonHovered ? ImGuiCol_ButtonHovered : ImGuiCol_Button;
    draw->AddRectFilled(buttonMin, buttonMax, ImGui::GetColorU32(buttonColor),
        style.FrameRounding, ImDrawFlags_RoundCornersLeft);
    if (style.FrameBorderSize > 0.0f) {
        draw->AddRect(buttonMin, buttonMax, ImGui::GetColorU32(ImGuiCol_Border),
            style.FrameRounding, ImDrawFlags_RoundCornersLeft, style.FrameBorderSize);
    }
    ImGui::RenderTextClipped(buttonMin, buttonMax, "Earthworks", nullptr, nullptr, style.ButtonTextAlign);
    ImGui::PopStyleColor();

    ImGui::SameLine(0, 0);
    ImGui::InvisibleButton("##MoveEarthworksLauncher", {gripWidth, height});
    if (ImGui::IsItemActivated()) dragOrigin = pos;
    gripHeld = ImGui::IsItemActive();
    if (!gripHeld && positionChanged) {
        SaveGlobalSettings();
        positionChanged = false;
    }

    const bool hovered = ImGui::IsItemHovered();
    const auto gripMin = ImGui::GetItemRectMin();
    const auto gripMax = ImGui::GetItemRectMax();
    const auto gripColor = gripHeld ? ImGuiCol_ButtonActive : hovered ? ImGuiCol_ButtonHovered : ImGuiCol_Button;
    draw->AddRectFilled(gripMin, gripMax, ImGui::GetColorU32(gripColor),
        style.FrameRounding, ImDrawFlags_RoundCornersRight);
    const ImVec2 center{(gripMin.x + gripMax.x) * 0.5f, (gripMin.y + gripMax.y) * 0.5f};
    for (int row = -1; row <= 1; ++row) {
        const float y = center.y + row * 5.0f;
        draw->AddCircleFilled({center.x - 2.5f, y}, 1.35f, IM_COL32(75, 54, 39, 255));
        draw->AddCircleFilled({center.x + 2.5f, y}, 1.35f, IM_COL32(75, 54, 39, 255));
    }
    if (hovered && !gripHeld) ImGui::SetItemTooltip("%s",localization::Tr("Drag to move Earthworks"));
    ImGui::End();
    ImGui::PopStyleVar(3);
}

bool BeginProjectDialog(const char* title)
{
    if(!ImGui::BeginPopupModal(localization::Label(title).c_str(),nullptr,ImGuiWindowFlags_AlwaysAutoResize))return false;
    if(dismissProjectDialog) {
        ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
        return false;
    }
    RememberRect(&popupRect);
    popupRectValid=true;
    return true;
}
void DrawProjectsPanel(const Snapshot& s, ImVec2 display);
void DrawInterface(const Snapshot& s)
{
    targetHeightEditing = false;
    nameTextEditing = false;
    settingsDistanceEditing = false;
    popupRectValid=false;
    warningRectValid=false;
    siteTableRectValid=false;
    facilityTableRectValid=false;
    sitePointListRectValid=false;
    rampBodyRectValid=false;projectBodyRectValid=false;settingsBodyRectValid=false;dimensionsRectValid=false;dimensionsPopupRectValid=false;blueprintRectValid=false;sectionRectValid=false;sectionOtherPreviewValid=false;sectionDirectionFrom=0;sectionDirectionToward=1;
    const uint64_t dimensionSite=s.creatingSite?0:s.editingSiteId;
    if(!s.siteEditorOpen||!s.ready||s.generation!=dimensionsGeneration||dimensionSite!=dimensionsSite||s.selectedNamedProjectId!=dimensionsProject){
        sectionOpen=false;sectionMinimized=false;dimensionsOpen=false;dimensionsMinimized=false;rotationPivot=precision_dimensions::CenterPivot;
        dimensionsGeneration=s.generation;dimensionsSite=dimensionSite;dimensionsProject=s.selectedNamedProjectId;
    }
    if(!s.canApplyUniformRamp)dimensionsOpen=false;
    EnsureLayout();
    SetWinterWireframeMode(HighContrastColors());
    if (!s.ready || s.terrainMismatchWarning) {
        panelOpen=false;
        panelRectValid=false;
        settingsRectValid=false;
        editorRectValid=false;
    }
    if(panelOpen && s.cameraValid && s.workforce.buildingValid) {
        const auto p=s.workforce.building.position;
        const auto colour=IM_COL32(255,100,255,255);
        Line(s,{p.x-5,p.y+1,p.z},{p.x+5,p.y+1,p.z},colour,3);
        Line(s,{p.x,p.y+1,p.z-5},{p.x,p.y+1,p.z+5},colour,3);
        Line(s,{p.x,p.y,p.z},{p.x,p.y+12,p.z},colour,3);
    }
    const auto display=ImGui::GetIO().DisplaySize;
    const bool mainMenuDrawn=TakeMainMenuDraw() && display.x>0 && display.y>0;
    const bool noticeWasVisible=extenderNotice.visible;
    extenderNotice.Update(terrainTools::extenderUnavailable,s.ready,mainMenuDrawn);
    if (!s.ready) {
        CloseSection(s);
        if(extenderNotice.visible) {
            if(!noticeWasVisible) host->log("earthworks  main menu detected. Showing Vanilla UI Extender notice.");
            DrawExtenderNotice(display);
        }
        return;
    }
    if (s.terrainMismatchWarning) {CloseSection(s);DrawTerrainMismatchWarning(s,display);return;}
    if (panelOpen) DrawProjectsPanel(s,display);
    if (!panelOpen) {panelRectValid=false;settingsRectValid=false;settingsOpen=false;popupRectValid=false;}
    DrawSettingsPanel(display);
    DrawSiteEditor(s,display);
    DrawDimensionsEditor(s,display);
    DrawBlueprintLibrary(s,display);
    DrawSectionEditor(s,display);
    if(s.facilityAssignmentWarning) DrawFacilityAssignmentWarning(s,display);
}

void DrawProjectsPanel(const Snapshot& s, ImVec2 display)
{
    if(focusProjects){ImGui::SetNextWindowFocus();focusProjects=false;}
    constexpr float headerHeight=56.0f;
    const bool collapsedThisFrame=ui_layout::Collapsed(panelMinimized,placementWindowsMinimized);
    const auto projectLayout=ui_layout::FitPlacement(layoutPreferences.projects,display.x,display.y,true,panelMinimized,placementWindowsMinimized);
    ImGui::SetNextWindowPos({projectLayout.x,projectLayout.y},ImGuiCond_Always);
    ImGui::SetNextWindowSize({projectLayout.w,projectLayout.h},ImGuiCond_Always);
    bool open=true;
    ImGui::PushStyleColor(ImGuiCol_WindowBg,{0,0,0,0});
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize,0.0f);
    ImGui::Begin("##EarthworksPanel",&open,ImGuiWindowFlags_NoTitleBar|ImGuiWindowFlags_NoSavedSettings|ImGuiWindowFlags_NoScrollbar|ImGuiWindowFlags_NoResize|ImGuiWindowFlags_NoMove|ImGuiWindowFlags_NoScrollWithMouse);
    ImGui::PopStyleVar();
    ImGui::PopStyleColor();
    auto* panelDraw=ImGui::GetWindowDrawList();
    const auto panelPos=ImGui::GetWindowPos(),panelSize=ImGui::GetWindowSize();
    DrawSiteEditorPaper(panelPos,panelSize,collapsedThisFrame);
    LayoutGrip("##MoveProjects",layoutPreferences.projects,projectLayout,display,true,false,projectMove,panelSize.x-112.0f);
    if(!collapsedThisFrame)LayoutGrip("##ResizeProjects",layoutPreferences.projects,projectLayout,display,true,true,projectResize);
    panelDraw->AddText({panelPos.x+11.0f,panelPos.y+29.5f-ImGui::GetTextLineHeight()*0.5f},IM_COL32(255,255,255,255),localization::Tr("Earthworks | Projects"));
    ImGui::PushStyleColor(ImGuiCol_Text,{1,1,1,1});
    ImGui::PushStyleColor(ImGuiCol_Button,{0.59f,0.235f,0.216f,1});
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered,{0.70f,0.31f,0.29f,1});
    ImGui::PushStyleColor(ImGuiCol_ButtonActive,{0.42f,0.14f,0.13f,1});
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,{0,0});
    ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize,0);
    ImGui::SetCursorScreenPos({panelPos.x+panelSize.x-104.0f,panelPos.y+14.5f});
    if(GameIconButton("##EarthworksSettingsButton",settingsIcon,"S",nullptr,{30.0f,30.0f},true))settingsOpen=!settingsOpen;
    ImGui::SameLine(0,4.0f);
    ImGui::SetCursorScreenPos({panelPos.x+panelSize.x-70.0f,panelPos.y+14.5f});
    ImGui::BeginDisabled(placementWindowsMinimized);
    if(ImGui::Button("-",{30.0f,30.0f})) { panelMinimized=!panelMinimized; }
    ImGui::EndDisabled();
    ImGui::SameLine(0,4.0f);
    if(ImGui::Button("X",{30.0f,30.0f})) open=false;
    ImGui::PopStyleVar(2);
    ImGui::PopStyleColor(4);
    if(!open) {
        panelOpen=false;leftRelease=true;
        ImGui::End();
        EW_DEBUG_LOG("earthworks  Projects window closed");
        return;
    }
    if(collapsedThisFrame || panelMinimized) {
        RememberRect(&panelRect); panelRectValid=true; ImGui::End();return;
    }
    ImGui::SetCursorScreenPos({panelPos.x+ImGui::GetStyle().WindowPadding.x,panelPos.y+headerHeight+ImGui::GetStyle().WindowPadding.y});
    ImGui::PushStyleColor(ImGuiCol_ChildBg,{0,0,0,0});
    ImGui::BeginChild("##ProjectsBody",{0,-18.0f},ImGuiChildFlags_None,ImGuiWindowFlags_None);
    ImGui::PopStyleColor();
    RememberTableRect(&projectBodyRect,&projectBodyRectValid,ImGui::GetWindowPos(),ImGui::GetWindowSize());
    const float extraListHeight=std::max(0.0f,panelSize.y-728.0f)*0.5f;
    static char nameBuffer[MaxSavedNameBytes+1]{};
    static Action renameAction=Action::RenameNamedProject;
    static uint64_t renameTarget=0;
    static uint64_t deleteTarget=0;
    static uint64_t deleteSiteTarget=0;
    const ImVec4 projectTabRed{150/255.0f,60/255.0f,55/255.0f,1.0f};
    ImGui::PushStyleColor(ImGuiCol_TabSelected,projectTabRed);
    ImGui::PushStyleColor(ImGuiCol_TabDimmedSelected,projectTabRed);
    ImGui::PushStyleColor(ImGuiCol_TabSelectedOverline,projectTabRed);
    ImGui::PushStyleColor(ImGuiCol_Tab,ImVec4{0.42f,0.22f,0.18f,1.0f});
    ImGui::PushStyleColor(ImGuiCol_TabDimmed,ImVec4{0.42f,0.22f,0.18f,1.0f});
    ImGui::PushStyleColor(ImGuiCol_TabHovered,projectTabRed);
    if(ImGui::BeginTabBar("Earthworks tabs")) {
        ImGui::PushStyleColor(ImGuiCol_Text,ImVec4{1,1,1,1});
        const bool projectsTabOpen=ImGui::BeginTabItem(localization::Label("Projects and Sites").c_str());
        ImGui::PopStyleColor();
        if(projectsTabOpen) {
            ImGui::AlignTextToFramePadding();ImGui::Text("%s",localization::Tr("Project"));ImGui::SameLine();
            ImGui::SetNextItemWidth(225);
            const char* selectedProject=s.projectContainerName[0]?s.projectContainerName:localization::Tr("No Project selected");
            if(ImGui::BeginCombo("##Project selector",selectedProject)) {
                for(size_t i=0;i<s.namedProjectCount;++i) {
                    const auto& named=s.namedProjects[i];const bool selected=named.id==s.selectedNamedProjectId;
                    if(ImGui::Selectable(named.name,selected))SendProject(Action::SelectNamedProject,named.id);
                    if(selected)ImGui::SetItemDefaultFocus();
                }
                ImGui::EndCombo();
            }
            ImGui::SameLine();
            if(GameIconButton("##NewProject",projectNewIcon,localization::Label("New").c_str(),localization::Tr("New Project"))) {
                std::vector<std::string> usedNames;for(size_t i=0;i<s.namedProjectCount;++i)usedNames.emplace_back(s.namedProjects[i].name);
                const auto proposed=localization::FreeProjectName(usedNames,localization::CurrentLanguage());
                strncpy_s(nameBuffer,proposed.c_str(),_TRUNCATE);renameAction=Action::CreateNamedProject;renameTarget=0;ImGui::OpenPopup(localization::Label("Project name").c_str());
            }
            ImGui::SameLine();ImGui::BeginDisabled(!s.selectedNamedProjectId);
            if(GameIconButton("##RenameProject",siteRenameIcon,localization::Label("Rename").c_str(),localization::Tr("Rename Project"))) {
                strncpy_s(nameBuffer,s.projectContainerName,_TRUNCATE);renameAction=Action::RenameNamedProject;
                renameTarget=s.selectedNamedProjectId;ImGui::OpenPopup(localization::Label("Project name").c_str());
            }
            ImGui::SameLine();
            if(GameIconButton("##DeleteProject",projectDeleteIcon,localization::Label("Delete").c_str(),localization::Tr("Delete Project"))) {
                deleteTarget=s.selectedNamedProjectId;ImGui::OpenPopup(localization::Label("Delete Project").c_str());
            }
            ImGui::EndDisabled();
            ImGui::Spacing();
            if(ImGui::Button(localization::Label("Blueprint Library").c_str()))OpenBlueprintLibrary();
            SameLineIfFits(LocalizedButtonWidth("Duplicate Project"));ImGui::BeginDisabled(!s.selectedNamedProjectId||!s.projectCount);
            if(ImGui::Button(localization::Label("Duplicate Project").c_str()))RequestBlueprint(s,true,false);
            SameLineIfFits(LocalizedButtonWidth("Save as Blueprint##Project"));if(ImGui::Button(localization::Label("Save as Blueprint##Project").c_str()))RequestBlueprint(s,true,true);
            ImGui::EndDisabled();
            SameLineIfFits(InfoIconDiameter());GameIconButton("##ProjectBlueprintHelp",nullptr,"i##ProjectBlueprintHelp",localization::Tr("Blueprint Library\nOpen saved Site and Project blueprints. Reuse them across maps and savegames or share files with other players.\n\nDuplicate Project\nCreate an independent copy of the complete Project and preserve the relative positions of all Sites.\n\nSave as Blueprint\nSave the Project as a reusable file. Work progress, vehicles and assigned facilities are not copied."));

            if(BeginProjectDialog("Project name")) {
                ImGui::Text("%s",renameAction==Action::CreateNamedProject?localization::Tr("Create Project"):localization::Tr("Rename Project"));
                ImGui::SetNextItemWidth(300);ImGui::InputText(localization::Label("Name").c_str(),nameBuffer,sizeof(nameBuffer));nameTextEditing|=ImGui::IsItemActive();
                if(ImGui::Button(localization::Label("Save").c_str())) {SendProjectText(renameAction,renameTarget,nameBuffer);ImGui::CloseCurrentPopup();}
                ImGui::SameLine();if(ImGui::Button(localization::Label("Cancel").c_str()))ImGui::CloseCurrentPopup();
                ImGui::EndPopup();
            }
            if(BeginProjectDialog("Delete Project")) {
                ImGui::TextWrapped("%s",localization::Tr("Delete this Project after you delete each Site with its X button."));
                if(ImGui::Button(localization::Label("Delete").c_str())) {SendProject(Action::DeleteNamedProject,deleteTarget);ImGui::CloseCurrentPopup();}
                ImGui::SameLine();if(ImGui::Button(localization::Label("Keep Project").c_str()))ImGui::CloseCurrentPopup();
                ImGui::EndPopup();
            }

            {
                if(!s.selectedNamedProjectId)ImGui::TextDisabled("%s",localization::Tr("Create a Project to manage Sites."));
                else if(!s.projectCount)ImGui::TextDisabled("%s",localization::Tr("No Sites in this Project yet."));
                bool openSiteRenamePopup=false,openSiteDeletePopup=false;
                ImGui::BeginChild("Sites list",{0,225.0f+extraListHeight},ImGuiChildFlags_Borders);
                ImGui::PushStyleVar(ImGuiStyleVar_CellPadding,{3.0f,3.0f});
                if(s.projectCount&&ImGui::BeginTable("Site rows",8,ImGuiTableFlags_BordersOuter|ImGuiTableFlags_BordersInnerV|ImGuiTableFlags_RowBg|ImGuiTableFlags_SizingStretchProp|ImGuiTableFlags_ScrollY)) {
                    const ImGuiTable* table=ImGui::GetCurrentTable();
                    if(table)RememberTableRect(&siteTableRect,&siteTableRectValid,table->OuterRect.Min,{table->OuterRect.GetWidth(),table->OuterRect.GetHeight()});
                    constexpr float priorityButtonGap=2.0f;
                    const float priorityControlWidth=24.0f*2.0f+priorityButtonGap+ImGui::GetStyle().CellPadding.x*2.0f;
                    const float priorityWidth=std::max(ImGui::CalcTextSize(localization::Tr("Order")).x+ImGui::GetStyle().CellPadding.x*2.0f,priorityControlWidth);
                    const float progressWidth=std::max(68.0f,ImGui::CalcTextSize(localization::Tr("Progress")).x+ImGui::GetStyle().CellPadding.x*2.0f);
                    const float workWidth=std::max({ImGui::CalcTextSize(localization::Tr("Restart")).x,ImGui::CalcTextSize(localization::Tr("Resume")).x,ImGui::CalcTextSize(localization::Tr("Pause")).x,ImGui::CalcTextSize(localization::Tr("Start")).x,ImGui::CalcTextSize(localization::Tr("Review")).x,ImGui::CalcTextSize(localization::Tr("Done")).x,ImGui::CalcTextSize(localization::Tr("Work")).x})+ImGui::GetStyle().FramePadding.x*2.0f+ImGui::GetStyle().CellPadding.x*2.0f+4.0f;
                    const float visibilityWidth=siteHideIcon&&siteShowIcon?30.0f:52.0f;
                    ImGui::TableSetupColumn(localization::Tr("Site"),ImGuiTableColumnFlags_WidthStretch,1.0f);
                    ImGui::TableSetupColumn(localization::Tr("State"),ImGuiTableColumnFlags_WidthFixed,std::max(44.0f,ImGui::CalcTextSize(localization::Tr("State")).x+2.0f*ImGui::GetStyle().CellPadding.x));
                    ImGui::TableSetupColumn(localization::Tr("Progress"),ImGuiTableColumnFlags_WidthFixed,progressWidth);
                    ImGui::TableSetupColumn(localization::Tr("Order"),ImGuiTableColumnFlags_WidthFixed,priorityWidth);
                    ImGui::TableSetupColumn(localization::Tr("Work"),ImGuiTableColumnFlags_WidthFixed,workWidth);
                    ImGui::TableSetupColumn("##VisibilityHeader",ImGuiTableColumnFlags_WidthFixed,visibilityWidth);
                    ImGui::TableSetupColumn("##CancelHeader",ImGuiTableColumnFlags_WidthFixed,30.0f);
                    ImGui::TableSetupColumn("##RenameHeader",ImGuiTableColumnFlags_WidthFixed,30.0f);
                    ImGui::TableNextRow(ImGuiTableRowFlags_Headers,32.0f);
                    ImGui::TableNextColumn();ImGui::TextUnformatted(localization::Tr("Site"));
                    ImGui::TableNextColumn();ImGui::TextUnformatted(localization::Tr("State"));
                    ImGui::TableNextColumn();ImGui::TextUnformatted(localization::Tr("Progress"));
                    ImGui::TableNextColumn();ImGui::TextUnformatted(localization::Tr("Order"));
                    ImGui::TableNextColumn();ImGui::TextUnformatted(localization::Tr("Work"));
                    ImGui::TableNextColumn();
                    if(!siteHideIcon||!siteShowIcon)ImGui::TextUnformatted(localization::Tr("Hide"));
                    else ImGui::Dummy({24,24});
                    ImGui::TableNextColumn();
                    ImGui::Dummy({24,24});
                    if(ImGui::IsItemHovered()) NativeTooltip(localization::Tr("Delete Site"));
                    ImGui::TableNextColumn();
                    ImGui::Dummy({24,24});
                    if(ImGui::IsItemHovered()) NativeTooltip(localization::Tr("Rename"));
                    auto drawIconButton=[](const char* id,ID3D11ShaderResourceView* texture,const char* tooltip,float iconSize=30.0f,bool center=true) {
                        if(!texture)return false;
                        if(center)ImGui::SetCursorPosX(ImGui::GetCursorPosX()+std::max(0.0f,(ImGui::GetContentRegionAvail().x-iconSize)*0.5f));
                        const auto pos=ImGui::GetCursorScreenPos();
                        const bool hovered=ImGui::IsMouseHoveringRect(pos,{pos.x+iconSize,pos.y+iconSize},true);
                        const ImTextureRef image(static_cast<ImTextureID>(reinterpret_cast<intptr_t>(texture)));
                        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,{0,0});
                        ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize,0.0f);
                        ImGui::PushStyleColor(ImGuiCol_Button,{0,0,0,0});
                        ImGui::PushStyleColor(ImGuiCol_ButtonHovered,{0,0,0,0});
                        ImGui::PushStyleColor(ImGuiCol_ButtonActive,{0,0,0,0});
                        const bool pressed=ImGui::ImageButton(id,image,{iconSize,iconSize},{0,0},{1,1},hovered?ImVec4{1,1,1,1}:ImVec4{0.82f,0.82f,0.82f,1});
                        ImGui::PopStyleColor(3);ImGui::PopStyleVar(2);
                        if(hovered&&tooltip) NativeTooltip(tooltip);
                        return pressed;
                    };
                    auto drawPriorityButton=[](const char* id,ID3D11ShaderResourceView* texture) {
                        if(!texture)return false;
                        constexpr ImVec2 hitSize{24.0f,28.0f},iconSize{20.0f,20.0f};
                        const bool pressed=ImGui::InvisibleButton(id,hitSize);
                        const bool hovered=ImGui::IsItemHovered();
                        const auto min=ImGui::GetItemRectMin();
                        const auto max=ImGui::GetItemRectMax();
                        const ImVec2 iconMin{min.x+(hitSize.x-iconSize.x)*0.5f,min.y+(hitSize.y-iconSize.y)*0.5f};
                        const ImVec2 iconMax{iconMin.x+iconSize.x,iconMin.y+iconSize.y};
                        const ImTextureRef image(static_cast<ImTextureID>(reinterpret_cast<intptr_t>(texture)));
                        ImGui::GetWindowDrawList()->AddImage(image,iconMin,iconMax,{0,0},{1,1},ImGui::GetColorU32(hovered?ImVec4{1,1,1,1}:ImVec4{0.82f,0.82f,0.82f,1}));
                        return pressed;
                    };
                    auto centerCellItem=[](float height) {
                        constexpr float rowHeight=44.0f,cellPaddingY=3.0f;
                        const float innerHeight=rowHeight-2.0f*cellPaddingY;
                        ImGui::SetCursorPosY(ImGui::GetCursorPosY()+std::max(0.0f,(innerHeight-height)*0.5f));
                    };
                    auto drawSiteStatusIcon=[&](const ProjectBrief& site) {
                        const float iconSize=site.needsReview?std::max(24.0f,WarningIconDiameter()):24.0f;
                        centerCellItem(iconSize);
                        ImGui::SetCursorPosX(ImGui::GetCursorPosX()+std::max(0.0f,(ImGui::GetContentRegionAvail().x-iconSize)*0.5f));
                        ImGui::Dummy({iconSize,iconSize});
                        const ImVec2 min=ImGui::GetItemRectMin();
                        const ImVec2 max=ImGui::GetItemRectMax();
                        ImDrawList* draw=ImGui::GetWindowDrawList();
                        ID3D11ShaderResourceView* nativeIcon=nullptr;
                        // The review badge is drawn directly in the cell; never load a
                        // rectangular warning image. Keep the existing status priority.
                        if(!site.needsReview) {
                            if(site.status==ProjectStatus::Queued||site.status==ProjectStatus::Waiting)nativeIcon=siteStatusWaitingIcon;
                            else if(site.status==ProjectStatus::Completed)nativeIcon=siteStatusCompletedIcon;
                        }
                        if(nativeIcon) {
                            const ImTextureRef image(static_cast<ImTextureID>(reinterpret_cast<intptr_t>(nativeIcon)));
                            draw->AddImage(image,min,max);
                        } else {
                            const ImVec2 center{(min.x+max.x)*0.5f,(min.y+max.y)*0.5f};
                            const bool running=site.status==ProjectStatus::Running;
                            const bool paused=site.status==ProjectStatus::Paused;
                            const bool draft=site.status==ProjectStatus::Draft;
                            const bool review=site.needsReview;
                            const ImU32 fill=review?IM_COL32(207,141,34,255):running?IM_COL32(71,145,76,255):draft?IM_COL32(120,132,141,255):IM_COL32(126,105,78,255);
                            const float radius=review?WarningIconDiameter()*0.5f-0.5f:10.0f;
                            draw->AddCircleFilled(center,radius,fill,24);
                            draw->AddCircle(center,radius,review?IM_COL32(167,107,32,255):IM_COL32(86,66,47,255),24,1.0f);
                            if(review) {
                                // Amber warning is 125% of the help icon diameter.
                                draw->AddRectFilled({center.x-radius*0.14f,center.y-radius*0.60f},{center.x+radius*0.14f,center.y+radius*0.24f},IM_COL32(255,248,230,255),radius*0.14f);
                                draw->AddCircleFilled({center.x,center.y+radius*0.56f},radius*0.15f,IM_COL32(255,248,230,255),12);
                            } else if(running) {
                                draw->AddTriangleFilled({center.x-3.0f,center.y-5.0f},{center.x-3.0f,center.y+5.0f},{center.x+5.0f,center.y},IM_COL32(255,248,230,255));
                            } else if(paused) {
                                draw->AddRectFilled({center.x-4.0f,center.y-5.0f},{center.x-1.0f,center.y+5.0f},IM_COL32(255,248,230,255),0.5f);
                                draw->AddRectFilled({center.x+1.0f,center.y-5.0f},{center.x+4.0f,center.y+5.0f},IM_COL32(255,248,230,255),0.5f);
                            } else if(draft) {
                                draw->AddCircle(center,5.0f,IM_COL32(255,248,230,255),16,1.5f);
                                draw->AddLine({center.x+3.5f,center.y+3.5f},{center.x+7.0f,center.y+7.0f},IM_COL32(255,248,230,255),1.5f);
                            } else {
                                // A missing native asset should not make a queued, waiting, or
                                // completed Site look paused. Use a clock for queued/waiting and
                                // a check for completed as a visual fallback.
                                if(site.status==ProjectStatus::Completed) {
                                    draw->AddLine({center.x-5.0f,center.y},{center.x-1.5f,center.y+4.0f},IM_COL32(255,248,230,255),2.0f);
                                    draw->AddLine({center.x-1.5f,center.y+4.0f},{center.x+6.0f,center.y-5.0f},IM_COL32(255,248,230,255),2.0f);
                                } else {
                                    draw->AddCircle(center,5.0f,IM_COL32(255,248,230,255),20,1.5f);
                                    draw->AddLine(center,{center.x,center.y-3.5f},IM_COL32(255,248,230,255),1.5f);
                                    draw->AddLine(center,{center.x+3.0f,center.y+1.5f},IM_COL32(255,248,230,255),1.5f);
                                }
                            }
                        }
                    };
                    for(size_t i=0;i<s.projectCount;++i) {
                        const auto& site=s.projects[i];ImGui::PushID(static_cast<int>(site.id));
                        ImGui::TableNextRow(ImGuiTableRowFlags_None,44.0f);
                        ImGui::TableNextColumn();
                        char label[96];sprintf_s(label,"%s",site.name);
                        centerCellItem(38.0f);
                        if(ImGui::Selectable("##SelectSiteRow",s.projectId==site.id,ImGuiSelectableFlags_None,{0,38}))SendProject(Action::SelectProject,site.id);
                        const auto siteLabelMin=ImGui::GetItemRectMin();
                        const auto siteLabelMax=ImGui::GetItemRectMax();
                        const float siteLabelY=siteLabelMin.y+(siteLabelMax.y-siteLabelMin.y-ImGui::GetTextLineHeight())*0.5f;
                        ImGui::GetWindowDrawList()->AddText({siteLabelMin.x+4.0f,siteLabelY},ImGui::GetColorU32(ImGuiCol_Text),label);
                        ImGui::TableNextColumn();drawSiteStatusIcon(site);
                        ImGui::TableNextColumn();char progressLabel[24];sprintf_s(progressLabel,"%.1f%%",site.progress*100.0f);centerCellItem(28.0f);ImGui::ProgressBar(site.progress,{ImGui::GetContentRegionAvail().x,28},progressLabel);
                        if(ImGui::IsItemHovered())ImGui::SetTooltip("%s",localization::Tr("Estimated completion; review recalculates remaining work from actual terrain."));
                        ImGui::TableNextColumn();
                        centerCellItem(32.0f);
                        const bool movable=ProjectCanMove(site.status);const float moveWidth=(ImGui::GetContentRegionAvail().x-ImGui::GetStyle().ItemSpacing.x)*0.5f;
                        ImGui::BeginDisabled(!movable);
                        if(siteMoveUpIcon&&siteMoveDownIcon) {
                            if(drawPriorityButton("##MoveSiteUp",siteMoveUpIcon))SendProject(Action::MoveProjectUp,site.id);
                            ImGui::SameLine(0.0f,priorityButtonGap);
                            if(drawPriorityButton("##MoveSiteDown",siteMoveDownIcon))SendProject(Action::MoveProjectDown,site.id);
                        } else {
                            if(ImGui::Button("↑",{moveWidth,32}))SendProject(Action::MoveProjectUp,site.id);
                            ImGui::SameLine(0.0f,priorityButtonGap);if(ImGui::Button("↓",{moveWidth,32}))SendProject(Action::MoveProjectDown,site.id);
                        }
                        ImGui::EndDisabled();
                        ImGui::TableNextColumn();Action workAction=Action::StartProject;const char* workLabel="Done";bool workEnabled=false;
                        if(site.status==ProjectStatus::Queued){workAction=Action::StartProject;workLabel="Start";workEnabled=s.assignedFacilityCount!=0;}
                        else if(site.status==ProjectStatus::Running||site.status==ProjectStatus::Waiting){workAction=Action::PauseProject;workLabel="Pause";workEnabled=true;}
                        else if(site.status==ProjectStatus::Paused){workAction=site.needsReview?Action::ReviewResumeProject:Action::ResumeProject;workLabel=site.needsReview?"Review":"Resume";workEnabled=s.assignedFacilityCount!=0;}
                        else if(site.status==ProjectStatus::Completed){workAction=Action::RestartProject;workLabel="Restart";workEnabled=s.assignedFacilityCount!=0;}
                        centerCellItem(32.0f);ImGui::BeginDisabled(!workEnabled);if(ImGui::Button(localization::Label(workLabel).c_str(),{ImGui::GetContentRegionAvail().x,32}))SendProjectAction(workAction,site.id);ImGui::EndDisabled();
                        ImGui::TableNextColumn();centerCellItem(30.0f);
                        if(siteHideIcon&&siteShowIcon) {
                            if(drawIconButton("##ToggleSiteVisibility",site.visible?siteShowIcon:siteHideIcon,nullptr,24.0f))
                                SendProjectValue(Action::SetSiteVisibility,site.id,site.visible?0.0f:1.0f);
                        } else {
                            bool visible=site.visible;
                            if(ImGui::Checkbox("##ToggleSiteVisibility",&visible))SendProjectValue(Action::SetSiteVisibility,site.id,visible?1.0f:0.0f);
                        }
                        ImGui::TableNextColumn();
                        centerCellItem(30.0f);
                        if(siteCancelIcon) {
                            if(drawIconButton("##DeleteSite",siteCancelIcon,localization::Tr("Delete Site"),24.0f)) {
                                if(site.status==ProjectStatus::Completed)SendProject(Action::RemoveProject,site.id);
                                else {deleteSiteTarget=site.id;openSiteDeletePopup=true;}
                            }
                        } else if(ImGui::Button("×",{32,32})) {
                            if(site.status==ProjectStatus::Completed)SendProject(Action::RemoveProject,site.id);
                            else {deleteSiteTarget=site.id;openSiteDeletePopup=true;}
                        }
                        ImGui::TableNextColumn();
                        centerCellItem(30.0f);
                        if(siteRenameIcon) {
                            if(drawIconButton("##RenameSite",siteRenameIcon,localization::Tr("Rename Site"),24.0f)) {strncpy_s(nameBuffer,site.name,_TRUNCATE);renameAction=Action::RenameSite;renameTarget=site.id;openSiteRenamePopup=true;}
                        } else if(ImGui::Button("R",{32,32})) {strncpy_s(nameBuffer,site.name,_TRUNCATE);renameAction=Action::RenameSite;renameTarget=site.id;openSiteRenamePopup=true;}
                        ImGui::PopID();
                    }
                    ImGui::EndTable();
                }
                ImGui::PopStyleVar();
                ImGui::EndChild();
                if(openSiteRenamePopup)ImGui::OpenPopup(localization::Label("Site name").c_str());
                if(openSiteDeletePopup)ImGui::OpenPopup(localization::Label("Delete Site").c_str());
                if(BeginProjectDialog("Delete Site")) {
                    ImGui::TextWrapped("%s",localization::Tr("Delete this Site? Terrain changes already made will be kept."));
                    if(ImGui::Button(localization::Label("Delete Site").c_str())) {SendProject(Action::RemoveProject,deleteSiteTarget);deleteSiteTarget=0;ImGui::CloseCurrentPopup();}
                    ImGui::SameLine();if(ImGui::Button(localization::Label("Keep Site").c_str())) {deleteSiteTarget=0;ImGui::CloseCurrentPopup();}
                    ImGui::EndPopup();
                }
                ImGui::BeginDisabled(!s.selectedNamedProjectId);
                const char* draftAction=(s.creatingSite||s.plan.first)?"Continue draft":"New Site";
                const float actionRowWidth=ImGui::GetContentRegionAvail().x;
                const float spacing=ImGui::GetStyle().ItemSpacing.x;
                bool anyVisibleSite=false;
                for(size_t i=0;i<s.projectCount;++i)anyVisibleSite|=s.projects[i].visible;
                const char* visibilityAction=anyVisibleSite?"Hide Project Sites":"Show Project Sites";
                const float toggleWidth=std::max(std::min(190.0f,actionRowWidth*0.38f),LocalizedButtonWidth(visibilityAction));
                const bool actionSideBySide=LocalizedButtonWidth(draftAction)+toggleWidth+spacing<=actionRowWidth;
                if(ImGui::Button(localization::Label(draftAction).c_str(),{actionSideBySide?actionRowWidth-toggleWidth-spacing:actionRowWidth,36}))Send(Action::NewSite);
                if(actionSideBySide)ImGui::SameLine();
                ImGui::BeginDisabled(!s.projectCount);
                if(ImGui::Button(localization::Label(visibilityAction).c_str(),{actionSideBySide?toggleWidth:actionRowWidth,36}))SendProjectValue(Action::SetProjectSitesVisibility,s.selectedNamedProjectId,anyVisibleSite?0.0f:1.0f);
                ImGui::EndDisabled();
                ImGui::EndDisabled();
                ImGui::SeparatorText(localization::Tr("Facilities"));
                if(ImGui::SmallButton(localization::Label(showAllFacilities?"Hide other Projects":"Show all facilities").c_str()))showAllFacilities=!showAllFacilities;
                SameLineIfFits(LocalizedButtonWidth("Refresh"));if(ImGui::SmallButton(localization::Label("Refresh").c_str()))Send(Action::RefreshFacilities);
                ImGui::SameLine();ImGui::TextDisabled(localization::Tr("%u found"),s.facilityCandidateCount);
                if(ImGui::BeginTable("facilityTable",4,ImGuiTableFlags_Borders|ImGuiTableFlags_RowBg|ImGuiTableFlags_SizingStretchProp|ImGuiTableFlags_ScrollY,{0,142.5f+extraListHeight})) {
                    const ImGuiTable* table=ImGui::GetCurrentTable();
                    if(table)RememberTableRect(&facilityTableRect,&facilityTableRectValid,table->OuterRect.Min,{table->OuterRect.GetWidth(),table->OuterRect.GetHeight()});
                    ImGui::TableSetupColumn(localization::Tr("Facility"),ImGuiTableColumnFlags_WidthStretch,3.2f);
                    ImGui::TableSetupColumn(localization::Tr("Project"),ImGuiTableColumnFlags_WidthStretch,1.35f);
                    ImGui::TableSetupColumn(localization::Tr("Machines"),ImGuiTableColumnFlags_WidthFixed,std::max(32.0f,ImGui::CalcTextSize(localization::Tr("Machines")).x+2.0f));
                    ImGui::TableSetupColumn("",ImGuiTableColumnFlags_WidthFixed,std::max({32.0f,LocalizedButtonWidth("Remove"),LocalizedButtonWidth("Assign"),ImGui::CalcTextSize(localization::Tr("Assigned")).x})+2.0f);
                    ImGui::TableHeadersRow();
                    unsigned displayed=0;
                    for(unsigned i=0;i<s.facilityCandidateCount;++i) {
                        const auto& facility=s.facilityCandidates[i];
                        const bool assignedElsewhere=facility.assignedProjectId&&facility.assignedProjectId!=s.selectedNamedProjectId;
                        if(assignedElsewhere&&!showAllFacilities)continue;
                        ++displayed;ImGui::PushID(static_cast<int>(facility.id));ImGui::TableNextRow();
                        if(assignedElsewhere)ImGui::BeginDisabled(true);
                        ImGui::TableNextColumn();
                        // Single-line cells preserve compact row height; show the full text only if clipped.
                        const auto showName=[](const char* text) {
                            const bool clipped=ImGui::CalcTextSize(text).x>ImGui::GetContentRegionAvail().x;
                            ImGui::TextUnformatted(text);
                            if(clipped&&ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))NativeTooltip(text);
                        };
                        if(facility.generatedDisplayName) {
                            const auto facilityDisplayName=localization::FacilityDisplayName(facility.assetName,facility.displayName,true,localization::CurrentLanguage());
                            showName(facilityDisplayName.c_str());
                        } else if(facility.displayName[0])showName(facility.displayName);
                        else ImGui::TextDisabled("%s",localization::Tr("Name unavailable"));
                        ImGui::TableNextColumn();
                        if(assignedElsewhere)showName(facility.assignedProjectName);
                        else if(facility.assignedProjectId)showName(s.projectContainerName);
                        else ImGui::TextDisabled("%s",localization::Tr("Unassigned"));
                        ImGui::TableNextColumn();
                        const auto assigned=std::find_if(s.assignedFacilities.begin(),s.assignedFacilities.begin()+s.assignedFacilityCount,[&](const ProjectFacilityBrief& row){return row.id==facility.id;});
                        if(assigned!=s.assignedFacilities.begin()+s.assignedFacilityCount&&assigned->machineCountValid)
                            ImGui::Text("%u",assigned->eligibleMachines);
                        else ImGui::TextDisabled("%s",localization::Tr("—"));
                        ImGui::TableNextColumn();
                        if(assignedElsewhere)ImGui::TextDisabled("%s",localization::Tr("Assigned"));
                        else if(facility.assignedProjectId==s.selectedNamedProjectId) {
                            if(ImGui::SmallButton(localization::Label("Remove").c_str()))SendProject(Action::RemoveProjectFacility,facility.id);
                        } else {
                            ImGui::BeginDisabled(!s.selectedNamedProjectId);
                            if(ImGui::SmallButton(localization::Label("Assign").c_str()))SendProject(Action::AddProjectFacility,facility.id);
                            ImGui::EndDisabled();
                        }
                        if(assignedElsewhere)ImGui::EndDisabled();
                        ImGui::PopID();
                    }
                    ImGui::EndTable();
                    if(!displayed)ImGui::TextDisabled("%s",localization::Tr("No unassigned or current-Project facilities found."));
                }
                if(s.facilityListTruncated)ImGui::TextDisabled(localization::Tr("Showing the first %u facilities."),WorldEarthworksFacilities);
                else if(!s.facilityCandidateCount)ImGui::TextDisabled("%s",localization::Tr("No existing Earthworks facilities found in this republic."));
            }
            if(BeginProjectDialog("Site name")) {
                ImGui::Text("%s",localization::Tr("Rename Site"));ImGui::SetNextItemWidth(300);ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,{8.0f,6.0f});ImGui::InputText(localization::Label("Name").c_str(),nameBuffer,sizeof(nameBuffer));ImGui::PopStyleVar();nameTextEditing|=ImGui::IsItemActive();
                if(ImGui::Button(localization::Label("Save").c_str())) {SendProjectText(Action::RenameSite,renameTarget,nameBuffer);ImGui::CloseCurrentPopup();}
                ImGui::SameLine();if(ImGui::Button(localization::Label("Cancel").c_str()))ImGui::CloseCurrentPopup();ImGui::EndPopup();
            }
            ImGui::EndTabItem();
        }
#ifdef EARTHWORKS_DEVELOPER_UI
        ImGui::PushStyleColor(ImGuiCol_Text,ImVec4{1,1,1,1});
        const bool developerTabOpen=ImGui::BeginTabItem(localization::Label("Developer").c_str());
        ImGui::PopStyleColor();
        if(developerTabOpen) {
            if(ImGui::CollapsingHeader(localization::Label("Workforce inspector").c_str(),ImGuiTreeNodeFlags_DefaultOpen)) {
                const auto& w=s.workforce;
                ImGui::TextWrapped("%s",localization::Tr("Facility identity is detected from the dedicated Workshop asset name. Ordinary construction offices remain unchanged."));
                if(ImGui::Button(localization::Label("Find buildings").c_str())) Send(Action::InspectBuilding);
                ImGui::SameLine();if(ImGui::Button(localization::Label("Clear inspector").c_str())) Send(Action::ClearInspector);
                const bool inspectedFacility=w.selectedIsEarthworksFacility||w.building.earthworksFacility;
                const char* inspectorStatusKey=w.status;
                if(!inspectedFacility&&std::strcmp(w.status,"Building fields unreadable. No staffing or equipment conclusions are available.")==0)
                    inspectorStatusKey="inspector.other_building.unreadable";
                ImGui::TextWrapped("%s",localization::Tr(inspectorStatusKey));
                for(unsigned i=0;i<w.candidateCount;++i) {
                    const auto& b=w.candidates[i];ImGui::PushID(static_cast<int>(i));
                    char label[384];sprintf_s(label,localization::Tr("%s ID %u | %.1f m from click"),b.earthworksFacility?localization::Tr("Earthworks facility"):localization::Tr("Other building"),b.id,b.distance);
                    if(ImGui::Button((std::string(label)+"###ChooseBuilding").c_str()))Send(Action::ChooseBuilding,static_cast<float>(i));
                    ImGui::TextWrapped(localization::Tr("X %.1f Z %.1f | %s | category %d / subtype %d"),b.position.x,b.position.z,b.assetName,b.category,b.subtype);
                    ImGui::PopID();
                }
                if(w.selected && !w.buildingValid)ImGui::TextColored({0.55f,0.25f,0.08f,1},"%s",localization::Tr(inspectedFacility?"Building fields: UNAVAILABLE":"inspector.other_building.unavailable"));
                if(w.selected && w.buildingValid) {
                    ImGui::Text(localization::Tr("Building ID %u | slot %u | sample %u"),w.building.id,w.building.slot,w.samples);
                    ImGui::Text(localization::Tr("Origin X %.1f Z %.1f | category %d / %d"),w.building.position.x,w.building.position.z,w.building.category,w.building.subtype);
                    if(w.occupantsValid)ImGui::Text(localization::Tr("Occupant list: %u non-null / %u slots"),w.occupants,w.occupantSlots);
                    else ImGui::TextColored({0.55f,0.25f,0.08f,1},"%s",localization::Tr("Occupant list: UNAVAILABLE"));
                    if(w.parkedValid)ImGui::Text(localization::Tr("Parked list: %u native slots"),w.parkedSlots);
                    else ImGui::TextColored({0.55f,0.25f,0.08f,1},"%s",localization::Tr("Parked list: UNAVAILABLE"));
                    ImGui::Text(localization::Tr("Vehicle links: Home %u | Assignment %u | Parked %u"),w.homeCount,w.assignedCount,w.parkedCount);
                    ImGui::Text(localization::Tr("Showing %u of %u readable linked vehicles"),w.rowCount,w.matchedCount);
                    for(unsigned i=0;i<w.rowCount;++i) {
                        const auto& v=w.vehicles[i];
                        ImGui::Text(localization::Tr("ID %u | %s%s%s | %s | category %u"),v.id,v.home?"H ":"",v.assigned?"A ":"",v.parked?"P":"",v.groundworksMachine&&v.earthworksAllowed?localization::Tr("machine candidate"):localization::Tr("not a machine candidate"),v.category);
                        ImGui::TextWrapped("%s",v.type);
                        if(v.groundworksMachine) {
                            if(v.nativeJobStateValid)ImGui::Text(localization::Tr("Native job state: %d (raw)"),v.nativeJobState);
                            else ImGui::TextColored({0.55f,0.25f,0.08f,1},"%s",localization::Tr("Native job state: UNAVAILABLE"));
                            if(v.routeValid)ImGui::Text(localization::Tr("Route stops: %u | first stop is this facility: %s"),v.routeStopCount,v.firstRouteStopIsFacility?localization::Tr("yes"):localization::Tr("no"));
                            else ImGui::TextColored({0.55f,0.25f,0.08f,1},"%s",localization::Tr("Native route list: UNAVAILABLE"));
                        }
                    }
                    ImGui::TextWrapped("%s",localization::Tr("Raw job state and route stops are diagnostics, not proof of availability or reservation."));
                }
                if(ImGui::Button(localization::Label("Log inspector snapshot").c_str()))Send(Action::LogInspector);
            }
            ImGui::EndTabItem();
        }
#endif
        ImGui::EndTabBar();
    }
    ImGui::PopStyleColor(6);
    if (ImGui::Button(localization::Label("Close Projects").c_str(),{ImGui::GetContentRegionAvail().x,32})) {
        panelOpen=false;leftRelease=true;
    }
    ImGui::EndChild();
    RememberRect(&panelRect); panelRectValid=panelOpen; ImGui::End();
}
struct Diagram {
    ImVec2 origin,size;
    ImDrawList* draw;
    explicit Diagram(float height):origin(ImGui::GetCursorScreenPos()),size{ImGui::GetContentRegionAvail().x,height},draw(ImGui::GetWindowDrawList()) {
        draw->AddRectFilled(origin,{origin.x+size.x,origin.y+size.y},IM_COL32(247,231,205,180));
        draw->AddRect(origin,{origin.x+size.x,origin.y+size.y},IM_COL32(151,119,80,200));
    }
    void finish(){ImGui::Dummy(size);}
};
// Shared visual vocabulary; only draw-list geometry, never planning mutations.
constexpr ImU32 DiagramInk=IM_COL32(81,65,46,255),DiagramGreen=IM_COL32(70,118,75,255),DiagramAnchor=IM_COL32(192,111,25,255),DiagramReference=IM_COL32(143,123,95,255);
void DiagramDash(ImDrawList* draw,ImVec2 a,ImVec2 b,ImU32 color,float thickness=1.5f){
    const float dx=b.x-a.x,dy=b.y-a.y,len=std::hypot(dx,dy);
    if(len<=0.01f)return;
    for(float t=0;t<len;t+=10.0f){const float e=std::min(t+6.0f,len);draw->AddLine({a.x+dx*t/len,a.y+dy*t/len},{a.x+dx*e/len,a.y+dy*e/len},color,thickness);}
}
void DiagramCentered(ImDrawList* draw,float x,float y,ImU32 color,const char* text){draw->AddText({x-ImGui::CalcTextSize(text).x*.5f,y},color,text);}
// Place labels inside the plot but outside the axis heading and dimension bands.
void DiagramPointLabel(ImDrawList* draw,ImVec2 point,ImVec2 center,ImVec2 lo,ImVec2 hi,unsigned index){
    char label[16]{};sprintf_s(label,"P%u",index+1);const auto sz=ImGui::CalcTextSize(label);
    const float x=point.x<center.x?point.x-sz.x-7.0f:point.x+7.0f;
    const float y=point.y<center.y?point.y-sz.y-5.0f:point.y+5.0f;
    draw->AddText({std::clamp(x,lo.x,std::max(lo.x,hi.x-sz.x)),std::clamp(y,lo.y,std::max(lo.y,hi.y-sz.y))},DiagramInk,label);
}
void DiagramFillPlan(ImDrawList* draw,const Plan& plan,const std::vector<ImVec2>& points,ImU32 color){
    // Use existing triangulation but omit per-triangle AA edges (visible diagonal seams).
    const auto flags=draw->Flags;draw->Flags &= ~ImDrawListFlags_AntiAliasedFill;
    for(unsigned i=0;i<plan.triangleCount;++i){const auto& t=plan.triangles[i];draw->AddTriangleFilled(points[t[0]],points[t[1]],points[t[2]],color);}
    draw->Flags=flags;
}
void DrawPointSlopeDiagram(const precision_slope::Result& result,float fromHeight,int from,int to)
{
    if(ImGui::GetContentRegionAvail().x<240)return;
    ImGui::AlignTextToFramePadding();ImGui::TextUnformatted(localization::Tr("Point Slope Preview"));
    ImGui::SameLine();const float infoSize=InfoIconDiameter();
    GameIconButton("##PointSlopePreviewHelp",nullptr,"i##PointSlopePreviewHelp",localization::Tr("This diagram shows the planned slope between From P and To P.\nIt shows target heights, horizontal distance and height difference.\nThe line responds to the magnitude and sign of the grade; vertical tilt is exaggerated.\nUse the numeric slope values for the exact grade.\nThis is not a map preview or a terrain cross-section."),{infoSize,infoSize});
    const float w=ImGui::GetContentRegionAvail().x;
    const float h=std::clamp(w*.56f,210.0f,330.0f),f=ImGui::GetFontSize();
    Diagram d(h);const float left=d.origin.x+42.0f,right=d.origin.x+w-55.0f;
    const float mid=d.origin.y+h*.48f,tilt=static_cast<float>(diagram_geometry::Tilt(result.percent))*(h*.22f);
    const float y1=mid+tilt,y2=mid-tilt;
    char a[128]{},b[128]{},run[256]{},gradeText[96]{},rise[128]{};
    sprintf_s(a,localization::Tr("P%d: %.2f m"),from,static_cast<double>(fromHeight));sprintf_s(b,localization::Tr("P%d: %.2f m"),to,static_cast<double>(result.targetHeight));
    sprintf_s(run,localization::Tr("%.2f m horizontal"),result.horizontalMeters);
    sprintf_s(gradeText,u8"%+.2f%% / %+.2f°",result.percent,result.degrees);
    sprintf_s(rise,localization::Tr(u8"Δh %+.2f m"),result.riseMeters);
    DiagramCentered(d.draw,d.origin.x+w*.5f,d.origin.y+8,DiagramGreen,gradeText);
    d.draw->AddText({d.origin.x+10,d.origin.y+f+14},DiagramInk,a);
    d.draw->AddText({d.origin.x+w-10-ImGui::CalcTextSize(b).x,d.origin.y+f+14},DiagramInk,b);
    if(std::abs(tilt)>.01f)d.draw->AddTriangleFilled({left,y1},{right,y1},{right,y2},IM_COL32(135,174,136,78));
    DiagramDash(d.draw,{left,y1},{right,y1},DiagramReference);
    d.draw->AddLine({left,y1},{right,y2},DiagramGreen,2.5f);
    d.draw->AddCircleFilled({left,y1},5,DiagramAnchor);d.draw->AddCircleFilled({right,y2},4,DiagramGreen);
    if(std::abs(tilt)>.01f){const float x=right+10;d.draw->AddLine({x,y1},{x,y2},DiagramReference);d.draw->AddLine({x-4,y1},{x+4,y1},DiagramReference);d.draw->AddLine({x-4,y2},{x+4,y2},DiagramReference);}
    const float dimY=d.origin.y+h-f*2.1f;
    d.draw->AddLine({left,dimY},{right,dimY},DiagramReference);
    d.draw->AddLine({left,dimY-4},{left,dimY+4},DiagramReference);d.draw->AddLine({right,dimY-4},{right,dimY+4},DiagramReference);
    DiagramCentered(d.draw,(left+right)*.5f,dimY+5,DiagramInk,run);
    DiagramCentered(d.draw,(left+right)*.5f,d.origin.y+h*.74f,DiagramInk,rise);
    d.finish();ImGui::TextWrapped("%s",localization::Tr("Orange: fixed From P | Green: planned slope. Vertical tilt exaggerated; not a terrain section."));
}
void DrawRampDiagram(const Plan& plan,unsigned from,unsigned toward,const uniform_ramp::Result& ramp)
{
    if(ImGui::GetContentRegionAvail().x<240||plan.Width()<=0||plan.Depth()<=0||from>=plan.pointCount||toward>=plan.pointCount)return;
    ImGui::AlignTextToFramePadding();ImGui::TextUnformatted(localization::Tr("Ramp Preview"));
    ImGui::SameLine();const float infoSize=InfoIconDiameter();
    GameIconButton("##RampPreviewHelp",nullptr,"i##RampPreviewHelp",localization::Tr("This diagram shows the planned mathematical terrain shape,\nnot the actual map or the finished 3D terrain.\nGreen: planned crown or standard ramp plane.\nBrown: area occupied by custom side slopes.\nOrange: anchor point. Selected edge labels show custom inward grades in percent.\nBlue (L): longitudinal slope. Purple (T): transverse slope.\nProfiles show the virtual plane over projected footprint spans.\nVertical tilt is exaggerated; these are not terrain cross-sections.\nCrown size and shape depend on terrain heights, target heights\nand slope settings. Standard edge transitions and native terrain\ninterpolation can affect the final terrain shape."),{infoSize,infoSize});
    const auto profiles=ramp_preview::Build(ramp,from,toward);
    // Same plan view for ordinary and custom ramps, followed by two independent
    // virtual-plane profiles (not terrain cross-sections through the side slopes).
    const float available=ImGui::GetContentRegionAvail().x;
    const float h=std::clamp(available*.55f,210.0f,350.0f);
    Diagram d(h+200.0f);const float w=d.size.x;const auto origin=d.origin;auto* draw=d.draw;
    const auto projection=diagram_geometry::Fit(plan,plan,origin.x+48,origin.y+40,w-96,h-74);
    const auto screen=[&](custom_slopes::V q){const auto p=projection.Map(q.x,q.z);return ImVec2{static_cast<float>(p.x),static_cast<float>(p.y)};};
    draw->AddText({origin.x+10,origin.y+8},DiagramInk,localization::Tr("+X right / +Z down"));
    const auto vertex=[&](unsigned i){return screen({plan.points[i].x,plan.points[i].z});};
    std::vector<ImVec2> vertices;
    if(plan.customSlopes){
        const auto& profile=*plan.customSlopes;
        for(auto q:profile.polygon)vertices.push_back(screen(q));
        draw->AddConvexPolyFilled(vertices.data(),static_cast<int>(vertices.size()),IM_COL32(182,126,60,95));
        const auto flags=draw->Flags;draw->Flags &= ~ImDrawListFlags_AntiAliasedFill;
        for(const auto& piece:profile.crownPieces){vertices.clear();for(auto q:piece)vertices.push_back(screen(q));
            if(vertices.size()>=3)draw->AddConvexPolyFilled(vertices.data(),static_cast<int>(vertices.size()),IM_COL32(135,174,136,255));}
        draw->Flags=flags;
    } else {
        vertices.clear();for(unsigned i=0;i<plan.pointCount;++i)vertices.push_back(vertex(i));
        DiagramFillPlan(draw,plan,vertices,IM_COL32(135,174,136,150));
    }
    for(unsigned i=0;i<plan.pointCount;++i)draw->AddLine(vertex(i),vertex((i+1)%plan.pointCount),
        plan.customSlopes&&custom_slopes::Selected(*plan.customSlopes,i)?IM_COL32(180,90,25,255):IM_COL32(91,74,52,255),2.0f);
    const auto a=vertex(from),b=vertex(toward);
    const float dx=b.x-a.x,dy=b.y-a.y,len=std::hypot(dx,dy);
    if(len>0.1f){
        const float ux=dx/len,uy=dy/len;const ImVec2 mid{origin.x+w*0.5f,origin.y+(h+6)*0.5f};
        auto arrow=[&](float x,float y,ImU32 color,const char* label){const ImVec2 tip{mid.x+x*23,mid.y+y*23};draw->AddLine(mid,tip,color,2);draw->AddTriangleFilled(tip,{tip.x-x*7-y*4,tip.y-y*7+x*4},{tip.x-x*7+y*4,tip.y-y*7-x*4},color);draw->AddText({tip.x+3,tip.y+3},color,label);};
        arrow(ux,uy,IM_COL32(30,75,135,255),"L");arrow(-uy,ux,IM_COL32(80,45,115,255),"T");
    }
    const ImVec2 center{origin.x+w*.5f,origin.y+(h+6)*.5f};
    for(unsigned i=0;i<plan.pointCount;++i){const auto v=vertex(i);draw->AddCircleFilled(v,i==from?5.0f:3.0f,i==from?DiagramAnchor:DiagramInk);
        DiagramPointLabel(draw,v,center,{origin.x+5,origin.y+26},{origin.x+w-5,origin.y+h-4},i);
        if(plan.customSlopes&&custom_slopes::Selected(*plan.customSlopes,i)){
            const auto bEdge=vertex((i+1)%plan.pointCount);const ImVec2 m{(v.x+bEdge.x)*.5f,(v.y+bEdge.y)*.5f};
            char grade[32]{};sprintf_s(grade,"%.2f%%",plan.customSlopes->requested[i]*100.0);
            const auto sz=ImGui::CalcTextSize(grade);
            const float labelDx=m.x-center.x,labelDy=m.y-center.y,lenEdge=std::hypot(labelDx,labelDy);
            const float off=lenEdge>0.01f?14.0f/lenEdge:0.0f;
            const ImVec2 label{std::clamp(m.x+labelDx*off-sz.x*.5f,origin.x+5,std::max(origin.x+5,origin.x+w-sz.x-5)),std::clamp(m.y+labelDy*off-sz.y*.5f,origin.y+26,origin.y+h-sz.y-4)};
            draw->AddRectFilled({label.x-2,label.y-1},{label.x+sz.x+2,label.y+sz.y+1},IM_COL32(247,231,205,245));draw->AddText(label,IM_COL32(151,86,30,255),grade);
        }
    }
    if(profiles.valid){
        const ImU32 ink=IM_COL32(91,74,52,255);
        const auto row=[&](const ramp_preview::Axis& axis,float y,const char* label,ImU32 color){
            const float left=origin.x+14.0f,right=origin.x+w-14.0f,mid=origin.y+y+51.0f;
            const float tilt=static_cast<float>(axis.tilt)*23.0f;
            char summary[256]{};
            sprintf_s(summary,"%s: %+.2f%%",label,axis.percent);
            draw->AddText({left,origin.y+y+7.0f},color,summary);
            DiagramDash(draw,{left,mid},{right,mid},DiagramReference);
            draw->AddLine({left,mid+tilt},{right,mid-tilt},color,2.5f);
            draw->AddCircleFilled({left,mid+tilt},3.0f,color);
            draw->AddCircleFilled({right,mid-tilt},3.0f,color);
            char span[256]{};sprintf_s(span,localization::Tr(u8"%.2f m span | Δh %+.2f m"),axis.span,axis.rise);
            draw->AddText({left,origin.y+y+81.0f},ink,span);
        };
        draw->AddLine({origin.x,origin.y+h},{origin.x+w,origin.y+h},IM_COL32(151,119,80,200));
        row(profiles.longitudinal,h,localization::Tr("Longitudinal (L)"),IM_COL32(30,75,135,255));
        draw->AddLine({origin.x,origin.y+h+100},{origin.x+w,origin.y+h+100},IM_COL32(151,119,80,200));
        row(profiles.transverse,h+100,localization::Tr("Transverse (T)"),IM_COL32(80,45,115,255));
    }
    d.finish();
    if(plan.customSlopes)ImGui::TextWrapped("%s",localization::Tr("Green: crown | Brown: slope area (planning model)"));
    else ImGui::TextWrapped("%s",localization::Tr("Green: planned ramp plane before standard edge transitions"));
    ImGui::TextWrapped("%s",localization::Tr("Orange: anchor | L: positive longitudinal direction | T: positive transverse direction"));
    ImGui::TextWrapped("%s",localization::Tr("L/T profiles: virtual crown plane, projected footprint spans; vertical tilt exaggerated, not terrain cross-sections."));
}
void DrawDimensionsDiagram(const Plan& plan,const Plan& next,unsigned pivot,bool rotateOnly)
{
    if(ImGui::GetContentRegionAvail().x>=240&&next.Width()>0&&next.Depth()>0){
        const float available=ImGui::GetContentRegionAvail().x;
        Diagram diagram(std::clamp(available*.65f,245.0f,420.0f));
        const auto o=diagram.origin;const float w=diagram.size.x,h=diagram.size.y;
        const auto projection=diagram_geometry::Fit(plan,next,o.x+65,o.y+64,w-130,h-126);
        const auto screen=[&](Point point){const auto p=projection.Map(point.x,point.z);return ImVec2{static_cast<float>(p.x),static_cast<float>(p.y)};};
        std::vector<ImVec2> vertices;for(unsigned i=0;i<next.pointCount;++i)vertices.push_back(screen(next.points[i]));
        DiagramFillPlan(diagram.draw,next,vertices,IM_COL32(135,174,136,150));
        for(unsigned i=0;i<next.pointCount;++i)diagram.draw->AddLine(vertices[i],vertices[(i+1)%next.pointCount],DiagramGreen,2);
        const bool changed=!diagram_geometry::SameFootprint(plan,next);
        if(changed)for(unsigned i=0;i<plan.pointCount;++i)DiagramDash(diagram.draw,screen(plan.points[i]),screen(plan.points[(i+1)%plan.pointCount]),DiagramReference);
        const auto center=screen(SiteCentroid(next));
        for(unsigned i=0;i<next.pointCount;++i){const auto a=vertices[i];diagram.draw->AddCircleFilled(a,3.5f,DiagramGreen);
            DiagramPointLabel(diagram.draw,a,center,{o.x+5,o.y+27},{o.x+w-5,o.y+h-29},i);}
        const auto fixed=screen(pivot==precision_dimensions::CenterPivot?SiteCentroid(plan):plan.points[pivot]);
        diagram.draw->AddCircleFilled(fixed,6,DiagramAnchor);
        const auto dimensions=precision_dimensions::MeasureRectangle(next);
        if(dimensions.valid&&dimensions.rectangular){
            // Measure along the real edges, offset away from the proposed polygon.
            const auto measure=[&](unsigned i,unsigned j,double value){const auto a=vertices[i],b=vertices[j];const float dx=b.x-a.x,dy=b.y-a.y,edgeLength=std::hypot(dx,dy);
                if(edgeLength<=0.01f)return;
                const ImVec2 m{(a.x+b.x)*.5f,(a.y+b.y)*.5f};float nx=-dy/edgeLength,ny=dx/edgeLength;
                if(nx*(m.x-center.x)+ny*(m.y-center.y)<0){nx=-nx;ny=-ny;}
                const ImVec2 aa{a.x+nx*23,a.y+ny*23},bb{b.x+nx*23,b.y+ny*23};
                diagram.draw->AddLine(aa,bb,DiagramReference);diagram.draw->AddLine({aa.x-nx*4,aa.y-ny*4},{aa.x+nx*4,aa.y+ny*4},DiagramReference);diagram.draw->AddLine({bb.x-nx*4,bb.y-ny*4},{bb.x+nx*4,bb.y+ny*4},DiagramReference);
                char text[48]{};sprintf_s(text,localization::Tr("%.3f m"),value);const auto sz=ImGui::CalcTextSize(text);
                const ImVec2 label{std::clamp(m.x+nx*35-sz.x*.5f,o.x+5,std::max(o.x+5,o.x+w-sz.x-5)),std::clamp(m.y+ny*35-sz.y*.5f,o.y+27,o.y+h-sz.y-26)};
                diagram.draw->AddRectFilled({label.x-2,label.y-1},{label.x+sz.x+2,label.y+sz.y+1},IM_COL32(247,231,205,245));diagram.draw->AddText(label,DiagramInk,text);
            };measure(0,1,dimensions.length);measure(1,2,dimensions.width);
        }
        diagram.draw->AddText({o.x+10,o.y+8},DiagramInk,localization::Tr("+X right / +Z down"));
        diagram.finish();
        if(pivot==precision_dimensions::CenterPivot)ImGui::TextWrapped("%s",localization::Tr("Orange: center pivot | Green: proposed footprint"));
        else ImGui::TextWrapped(localization::Tr("Orange: %s P%u | Green: proposed footprint"),rotateOnly?localization::Tr("pivot"):localization::Tr("fixed corner"),pivot+1);
        if(changed)ImGui::TextWrapped("%s",localization::Tr("Dashed: original footprint (same scale)"));
    }
}
#include "blueprint_overlay.inl"
#include "terrain_section_overlay.inl"

// R5: separate editor, shares Site geometry history and the global layout store.
void DrawDimensionsEditor(const Snapshot& s,ImVec2 display)
{
    static bool wasOpen=false,rotateOnly=false;
    static uint64_t previousOpenSerial=~uint64_t{0};
    static uint64_t previousGeneration=~uint64_t{0},previousProject=~uint64_t{0},previousSite=~uint64_t{0},previousRevision=~uint64_t{0};
    static unsigned anchor=0;
    static double length=0,width=0,heading=0,delta=0;
    if(!dimensionsOpen||!s.siteEditorOpen||!s.canApplyUniformRamp||!s.editorPlan.complete){wasOpen=false;dimensionsRectValid=false;dimensionsPopupRectValid=false;return;}
    const Plan& plan=s.editorPlan;
    const uint64_t site=s.creatingSite?0:s.editingSiteId;
    const bool contextChanged=previousGeneration!=s.generation||previousProject!=s.selectedNamedProjectId||previousSite!=site||previousOpenSerial!=dimensionsOpenSerial;
    previousOpenSerial=dimensionsOpenSerial;
    if(!wasOpen||contextChanged){
        rotateOnly=plan.pointCount!=4;anchor=std::min(s.selectedSitePoint,3u);delta=0;
    }
    if(!wasOpen||contextChanged||previousRevision!=s.revision){
        const auto dimensions=precision_dimensions::MeasureRectangle(plan);
        if(dimensions.valid){length=dimensions.length;width=dimensions.width;heading=dimensions.degrees;}
        delta=0;
        previousGeneration=s.generation;previousProject=s.selectedNamedProjectId;previousSite=site;previousRevision=s.revision;
    }
    wasOpen=true;
    if(plan.pointCount!=4)rotateOnly=true;
    if(rotationPivot!=precision_dimensions::CenterPivot&&rotationPivot>=plan.pointCount)rotationPivot=precision_dimensions::CenterPivot;
    auto preference=layoutPreferences.dimensions;
    if(preference.x<0){const auto siteFit=ui_layout::Fit(layoutPreferences.editor,display.x,display.y,false,false,ui_layout::SiteMinimumWidth);preference.x=static_cast<int>(siteFit.x+siteFit.w+16);}
    const bool collapsed=ui_layout::Collapsed(dimensionsMinimized,placementWindowsMinimized);
    const auto window=ui_layout::FitPlacement(preference,display.x,display.y,false,dimensionsMinimized,placementWindowsMinimized);
    ImGui::SetNextWindowPos({window.x,window.y},ImGuiCond_Always);
    ImGui::SetNextWindowSize({window.w,window.h},ImGuiCond_Always);
    ImGui::PushStyleColor(ImGuiCol_WindowBg,{0,0,0,0});ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize,0.0f);
    ImGui::Begin("##EarthworksDimensionsEditor",nullptr,ImGuiWindowFlags_NoTitleBar|ImGuiWindowFlags_NoResize|ImGuiWindowFlags_NoMove|ImGuiWindowFlags_NoSavedSettings|ImGuiWindowFlags_NoScrollbar|ImGuiWindowFlags_NoScrollWithMouse);
    ImGui::PopStyleVar();ImGui::PopStyleColor();
    const auto pos=ImGui::GetWindowPos(),size=ImGui::GetWindowSize();
    DrawSiteEditorPaper(pos,size,collapsed);
    const float titleWidth=ImGui::CalcTextSize(localization::Tr("Dimensions Editor")).x;
    LayoutGrip("##MoveDimensions",layoutPreferences.dimensions,window,display,false,false,dimensionsMove,titleWidth+14.0f,false);
    const float rightGrip=titleWidth+22.0f+InfoIconDiameter();
    if(size.x-80.0f>rightGrip)LayoutGrip("##MoveDimensionsRight",layoutPreferences.dimensions,window,display,false,false,dimensionsMove,size.x-80.0f-rightGrip,false,rightGrip);
    if(!collapsed)LayoutGrip("##ResizeDimensions",layoutPreferences.dimensions,window,display,false,true,dimensionsResize,0.0f,false);
    ImGui::GetWindowDrawList()->AddText({pos.x+10,pos.y+27-ImGui::GetTextLineHeight()*0.5f},IM_COL32_WHITE,localization::Tr("Dimensions Editor"));
    ImGui::PushStyleColor(ImGuiCol_Text,{1,1,1,1});ImGui::PushStyleColor(ImGuiCol_Button,{0.66f,0.29f,0.25f,1});
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered,{0.76f,0.36f,0.32f,1});ImGui::PushStyleColor(ImGuiCol_ButtonActive,{0.57f,0.22f,0.19f,1});
    ImGui::SetCursorScreenPos({pos.x+titleWidth+20,pos.y+27.0f-InfoIconDiameter()*0.5f});GameIconButton("##DimensionsMainHelp",nullptr,"i##DimensionsMainHelp",localization::Tr("Dimensions Editor\nChange the horizontal geometry of a Site for roads, railways, embankments and other areas.\n\nTarget heights stay unchanged; resizing may change grades. Custom side slopes are recalculated with new terrain samples.\n\nApply Dimensions updates the shared plan, not the actual terrain. Undo restores the previous geometry."),{24,24},true,560.0f);
    ImGui::SetCursorScreenPos({pos.x+size.x-72,pos.y+11});ImGui::BeginDisabled(placementWindowsMinimized);if(ImGui::Button("-##DimensionsMinimize",{26,26}))dimensionsMinimized=!dimensionsMinimized;ImGui::EndDisabled();
    ImGui::SetCursorScreenPos({pos.x+size.x-38,pos.y+11});if(ImGui::Button("X##DimensionsClose",{26,26}))dimensionsOpen=false;
    ImGui::PopStyleColor(4);
    if(!collapsed&&!dimensionsMinimized&&dimensionsOpen){
        ImGui::SetCursorScreenPos({pos.x+12,pos.y+56});
        ImGui::PushStyleColor(ImGuiCol_ChildBg,{0,0,0,0});ImGui::BeginChild("##DimensionsBody",{0,-18},ImGuiChildFlags_None,ImGuiWindowFlags_None);ImGui::PopStyleColor();
        ImGui::PushStyleColor(ImGuiCol_Text,{0.20f,0.145f,0.105f,1.0f});
        ImGui::PushStyleColor(ImGuiCol_Button,{0.77f,0.64f,0.47f,1});ImGui::PushStyleColor(ImGuiCol_ButtonHovered,{0.86f,0.73f,0.55f,1});ImGui::PushStyleColor(ImGuiCol_ButtonActive,{0.70f,0.56f,0.39f,1});
        ImGui::AlignTextToFramePadding();ImGui::TextUnformatted(localization::Tr("Precision dimensions"));ImGui::SameLine();
        const float infoSize=InfoIconDiameter();
        GameIconButton("##DimensionsHelp",nullptr,"i##DimensionsHelp",localization::Tr("Precision dimensions\nCreate an exact rectangular footprint using four Site points.\n\nLength = P1-P2; width = P2-P3. Heading is absolute: +X = 0 degrees, +Z = 90 degrees.\n\nChoose a fixed corner. Apply Dimensions moves only the other points horizontally."),{infoSize,infoSize});
        ImGui::BeginDisabled(plan.pointCount!=4);
        ImGui::Checkbox(localization::Label("Rotate only").c_str(),&rotateOnly);ImGui::EndDisabled();ImGui::SameLine();GameIconButton("##DimensionsRotateHelp",nullptr,"i##DimensionsRotateHelp",localization::Tr("Rotate only\nTurn any complete shape by a relative angle without resizing it. Enter the rotation change in degrees, then apply."),{infoSize,infoSize});
        if(plan.pointCount!=4)ImGui::TextWrapped("%s",localization::Tr("Rectangle dimensions require four points. Rotation is available for this shape."));
        if(!rotateOnly){
            const auto measured=precision_dimensions::MeasureRectangle(plan);
            if(!measured.rectangular)ImGui::TextWrapped("%s",localization::Tr("Apply Dimensions converts this four-point outline into a rectangle."));
            char fixedLabel[16]{};sprintf_s(fixedLabel,"P%u",anchor+1);
            ImGui::SetNextItemWidth(170);
            if(ImGui::BeginCombo(localization::Label("Fixed corner").c_str(),fixedLabel)){
                RememberRect(&dimensionsPopupRect);dimensionsPopupRectValid=true;
                for(unsigned i=0;i<4;++i){char label[16]{};sprintf_s(label,"P%u",i+1);if(ImGui::Selectable(label,anchor==i))anchor=i;}
                ImGui::EndCombo();
            }
            PrecisionStepRow("Length (m)",localization::Tr("Length (m)"),&length,1.0);
            PrecisionStepRow("Width (m)",localization::Tr("Width (m)"),&width,1.0);
            PrecisionStepRow("Heading (degrees)",localization::Tr("Heading (degrees)"),&heading,1.0);
            SameLineIfFits(infoSize);GameIconButton("##DimensionsOrientationHelp",nullptr,"i##DimensionsOrientationHelp",localization::Tr("dimensions.orientation.help"),{infoSize,infoSize});
            ImGui::TextDisabled("%s",localization::Tr("P1-P2 = length; P2-P3 = width. +X = 0 deg; +Z = 90 deg."));
        }else{
            PrecisionStepRow("Rotation change (degrees)",localization::Tr("Rotation change (degrees)"),&delta,1.0);
            SameLineIfFits(infoSize);GameIconButton("##DimensionsRotationHelp",nullptr,"i##DimensionsRotationHelp",localization::Tr("dimensions.rotation.help"),{infoSize,infoSize});
        }
        char pivotLabel[64]{};if(rotationPivot==precision_dimensions::CenterPivot)strcpy_s(pivotLabel,localization::Tr("Center"));else sprintf_s(pivotLabel,"P%u",rotationPivot+1);
        ImGui::SetNextItemWidth(170);
        if(ImGui::BeginCombo(localization::Label("Rotation pivot (Ctrl)").c_str(),pivotLabel)){
            RememberRect(&dimensionsPopupRect);dimensionsPopupRectValid=true;
            if(ImGui::Selectable(localization::Label("Center").c_str(),rotationPivot==precision_dimensions::CenterPivot))rotationPivot=precision_dimensions::CenterPivot;
            for(unsigned i=0;i<plan.pointCount;++i){char label[16]{};sprintf_s(label,"P%u",i+1);if(ImGui::Selectable(label,rotationPivot==i))rotationPivot=i;}
            ImGui::EndCombo();
        }
        ImGui::SameLine();GameIconButton("##DimensionsPivotHelp",nullptr,"i##DimensionsPivotHelp",localization::Tr("dimensions.pivot.help"),{infoSize,infoSize});
        const auto result=rotateOnly?precision_dimensions::Rotate(plan,rotationPivot,delta):precision_dimensions::Rectangle(plan,anchor,length,width,heading);
        ImGui::Separator();ImGui::AlignTextToFramePadding();ImGui::TextUnformatted(localization::Tr("Dimensions Preview"));ImGui::SameLine();
        GameIconButton("##DimensionsPreviewHelp",nullptr,"i##DimensionsPreviewHelp",localization::Tr("Geometric top-down diagram of the proposed horizontal footprint.\nGreen is the proposed footprint; dashed brown is the original footprint (if different).\nThe orange point is the fixed corner or rotation pivot. Both footprints use the same scale.\nDimensions are actual horizontal edge lengths, not the axis-aligned bounds.\nThe numeric dimensions are measured from the stored planning coordinates.\nIt is not a map image, terrain cross-section or finished 3D terrain."),{infoSize,infoSize});
        if(result.valid){
            const auto& next=result.plan;
            DrawDimensionsDiagram(plan,next,rotateOnly?rotationPivot:anchor,rotateOnly);
            const auto measured=precision_dimensions::MeasureRectangle(next);
            if(measured.valid&&measured.rectangular)ImGui::TextWrapped(localization::Tr("Length %.3f m | Width %.3f m | Heading %.3f deg"),measured.length,measured.width,measured.degrees);
            double perimeter=0;for(unsigned i=0;i<next.pointCount;++i)perimeter+=precision_dimensions::Length(precision_dimensions::Difference(next.points[i],next.points[(i+1)%next.pointCount]));
            ImGui::Text(localization::Tr("Area %.2f m2 | Perimeter %.2f m"),next.FootprintArea(),perimeter);
        }else ImGui::TextWrapped("%s",localization::Tr("Invalid dimensions or rotation. Keep at least 5 m between points."));
        ImGui::TextWrapped("%s",localization::Tr("Target heights stay unchanged. Resizing can change the slope between points."));
        if(plan.customSlopes)ImGui::TextWrapped("%s",localization::Tr("Existing custom grades are kept and the crown is recalculated at the destination. If they do not fit, the previous plan is kept."));
        if(s.lockToGrid)ImGui::TextWrapped("%s",localization::Tr("Precision edits are not snapped to the terrain grid. Lock to grid stays enabled for drawing."));
        ImGui::BeginDisabled(!result.valid||s.mode!=PickMode::None||GeometryDragPending());
        if(ImGui::Button(localization::Label(rotateOnly?"Apply Rotation":"Apply Dimensions").c_str()))SendPrecisionGeometry(s,rotateOnly?Action::RotateSiteShape:Action::SetRectangleDimensions,rotateOnly?rotationPivot:anchor,rotateOnly?delta:heading,length,width);
        ImGui::EndDisabled();
        if(s.siteActionError[0])ImGui::TextWrapped("%s",localization::TrMessage(s.siteActionError).c_str());
        ImGui::PopStyleColor(4);ImGui::EndChild();
    }
    RememberRect(&dimensionsRect);dimensionsRectValid=dimensionsOpen;if(!dimensionsOpen)dimensionsPopupRectValid=false;ImGui::End();
    if(!dimensionsOpen)wasOpen=false;
}
void DrawSiteEditor(const Snapshot& s,ImVec2 display)
{
    SetHoveredSitePoint(0,MaxSitePoints);
    static char renameBuffer[MaxSavedNameBytes+1]{};
    static char draftNameBuffer[MaxSavedNameBytes+1]{};
    static bool draftNameWasActive=false;
    static bool renameEditing=false;
    static bool slopeEditorExpanded=false,slopeInDegrees=false;
    static bool rampSelected=false,rampDegrees=false;
    static bool rampInitialized=false;
    static int rampFrom=1,rampToward=2;
    static double rampAlong=0.0,rampCross=0.0;
    static bool rampCustom=false;
    static custom_slopes::Grades rampEdges{};
    static std::shared_ptr<const custom_slopes::Profile> displayedRampProfile;
    static unsigned displayedRampPointCount=0;
    static std::optional<site_edit_history::Geometry> displayedRampGeometry;
    static std::optional<site_edit_history::Geometry> displayedPointGeometry;
    static uint64_t customPreviewRevision=~uint64_t{0};
    static int customPreviewFrom=0,customPreviewToward=0;
    static double customPreviewAlong=0,customPreviewCross=0;
    static bool customPreviewDegrees=false;
    static custom_slopes::Grades customPreviewGrades{};
    static custom_slopes::RampResult customPreview{};
    static int slopeFrom=1,slopeTo=2;
    static double slopeRequest=0.0;
    static uint64_t slopeEditorGeneration=~uint64_t{0},slopeEditorSite=~uint64_t{0},slopeEditorProject=~uint64_t{0};
    static uint64_t renameEditingSite=0;
    if(!s.siteEditorOpen||(!s.editorPlan.pointCount&&!s.creatingSite)) {
        editorRectValid=false;slopeEditorExpanded=false;rampSelected=false;rampInitialized=false;
        if(!s.siteEditorOpen)editorWasDragged=false;
        if(!s.creatingSite)draftNameWasActive=false;
        return;
    }
    if(s.creatingSite&&!draftNameWasActive)strncpy_s(draftNameBuffer,s.siteDraftName,_TRUNCATE);
    draftNameWasActive=s.creatingSite;
    if(!s.creatingSite&&renameEditingSite!=s.editingSiteId) {renameEditingSite=s.editingSiteId;renameEditing=false;}
    const Plan& plan=s.editorPlan;
    if(slopeEditorGeneration!=s.generation||slopeEditorSite!=s.editingSiteId||slopeEditorProject!=s.selectedNamedProjectId) {
        slopeEditorExpanded=false;rampSelected=false;rampInitialized=false;displayedPointGeometry.reset();displayedRampGeometry.reset();slopeEditorGeneration=s.generation;
        slopeEditorSite=s.editingSiteId;slopeEditorProject=s.selectedNamedProjectId;
    }
    if(!plan.complete||(s.projectStatus==ProjectStatus::Completed&&!s.creatingSite)){slopeEditorExpanded=false;rampSelected=false;rampInitialized=false;}
    const bool showActionError=s.siteActionError[0]&&(!s.creatingSite||!s.siteDraftError[0]||strcmp(s.siteActionError,s.siteDraftError)!=0);
    double groundTotal=0;for(float value:plan.ground)groundTotal+=value;
    const float groundMean=plan.ground.empty()?plan.target:static_cast<float>(groundTotal/static_cast<double>(plan.ground.size()));
    static uint64_t trackedSite=0;
    const uint64_t siteKey=s.creatingSite?~uint64_t{0}:s.editingSiteId;
    if(s.creatingSite&&focusNewSite){ImGui::SetNextWindowFocus();editorMinimized=false;focusNewSite=false;}
    if(siteKey!=trackedSite){trackedSite=siteKey;editorMinimized=false;}
    const bool collapsed=ui_layout::Collapsed(editorMinimized,placementWindowsMinimized);
    const auto siteLayout=ui_layout::FitPlacement(layoutPreferences.editor,display.x,display.y,false,editorMinimized,placementWindowsMinimized,ui_layout::SiteMinimumWidth);
    ImGui::SetNextWindowPos({siteLayout.x,siteLayout.y},ImGuiCond_Always);
    ImGui::SetNextWindowSize({siteLayout.w,siteLayout.h},ImGuiCond_Always);
    ImGui::PushStyleColor(ImGuiCol_WindowBg,{0,0,0,0});
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize,0.0f);
    ImGui::Begin("##EarthworksSiteEditor",nullptr,ImGuiWindowFlags_NoTitleBar|ImGuiWindowFlags_NoResize|ImGuiWindowFlags_NoMove|ImGuiWindowFlags_NoSavedSettings|ImGuiWindowFlags_NoScrollbar|ImGuiWindowFlags_NoScrollWithMouse);
    ImGui::PopStyleVar();ImGui::PopStyleColor();
    const auto pos=ImGui::GetWindowPos(),size=ImGui::GetWindowSize();
    DrawSiteEditorPaper(pos,size,collapsed);
    const char* editorTitle=s.creatingSite?localization::Tr("New Site"):localization::Tr("Site editor");
    const float editorTitleWidth=ImGui::CalcTextSize(editorTitle).x;
    LayoutGrip("##MoveSiteEditor",layoutPreferences.editor,siteLayout,display,false,false,editorMove,editorTitleWidth+14.0f);
    const float editorRightGrip=editorTitleWidth+22.0f+InfoIconDiameter();
    if(size.x-80.0f>editorRightGrip)LayoutGrip("##MoveSiteEditorRight",layoutPreferences.editor,siteLayout,display,false,false,editorMove,size.x-80.0f-editorRightGrip,true,editorRightGrip);
    if(!collapsed)LayoutGrip("##ResizeSiteEditor",layoutPreferences.editor,siteLayout,display,false,true,editorResize,0.0f,true,0.0f,ui_layout::SiteMinimumWidth);
    const auto movedPos=ImGui::GetWindowPos();
    ImGui::GetWindowDrawList()->AddText({movedPos.x+10.0f,movedPos.y+27.0f-ImGui::GetTextLineHeight()*0.5f},IM_COL32(255,255,255,255),editorTitle);
    if(editorRightGrip<size.x-80.0f){
        ImGui::SetCursorScreenPos({movedPos.x+editorTitleWidth+20.0f,movedPos.y+27.0f-InfoIconDiameter()*0.5f});
        GameIconButton("##SiteEditorMainHelp",nullptr,"i##SiteEditorMainHelp",localization::Tr("site.editor.main.help"),{0,0},true,560.0f);
    }
    ImGui::PushStyleColor(ImGuiCol_Text,{0.20f,0.145f,0.105f,1.0f});
    ImGui::PushStyleColor(ImGuiCol_Button,{0.77f,0.64f,0.47f,1});
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered,{0.86f,0.73f,0.55f,1});
    ImGui::PushStyleColor(ImGuiCol_ButtonActive,{0.70f,0.56f,0.39f,1});
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,{0,0});
    ImGui::PushStyleColor(ImGuiCol_Text,{1,1,1,1});
    ImGui::PushStyleColor(ImGuiCol_Button,{0.66f,0.29f,0.25f,1});
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered,{0.76f,0.36f,0.32f,1});
    ImGui::PushStyleColor(ImGuiCol_ButtonActive,{0.57f,0.22f,0.19f,1});
    ImGui::SetCursorScreenPos({movedPos.x+size.x-72.0f,movedPos.y+11.0f});
    ImGui::BeginDisabled(placementWindowsMinimized);
    if(ImGui::Button("-",{26,26}))editorMinimized=!editorMinimized;
    ImGui::EndDisabled();
    ImGui::SetCursorScreenPos({movedPos.x+size.x-38.0f,movedPos.y+11.0f});
    if(ImGui::Button("X",{26,26}))Send(Action::CloseSiteEditor);
    ImGui::PopStyleColor(4);
    if(collapsed||editorMinimized) {
        ImGui::PopStyleVar();ImGui::PopStyleColor(4);
        RememberRect(&editorRect);editorRectValid=true;ImGui::End();
        return;
    }
    ImGui::SetCursorScreenPos({movedPos.x+12.0f,movedPos.y+56.0f});
    // Fixed header and grip, scrollable content at every window size.
    ImGui::PushStyleColor(ImGuiCol_ChildBg,{0,0,0,0});
    ImGui::BeginChild("##SiteEditorBody",{0,-18.0f},ImGuiChildFlags_None,ImGuiWindowFlags_None);
    ImGui::PopStyleColor();
    RememberTableRect(&rampBodyRect,&rampBodyRectValid,ImGui::GetWindowPos(),ImGui::GetWindowSize());
    auto coloredWrapped=[](const ImVec4& color,const char* format,auto... args){
        ImGui::PushTextWrapPos(0.0f);ImGui::TextColored(color,format,args...);ImGui::PopTextWrapPos();
    };
    auto disabledWrapped=[](const char* text){
        ImGui::PushTextWrapPos(0.0f);ImGui::TextDisabled("%s",text);ImGui::PopTextWrapPos();
    };
    auto drawSafetyChecks=[&]() {
        int safeAngles=static_cast<int>(plan.safeAngles);
        const char* modes[]={localization::Tr("None"),localization::Tr("Roads"),localization::Tr("Vanilla")};
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,{10.0f,5.0f});
        const float controlHeight=ImGui::GetFrameHeight();
        ImGui::AlignTextToFramePadding();ImGui::TextUnformatted(localization::Tr("Safe angles"));ImGui::SameLine();
        ImGui::SetNextItemWidth(std::max(1.0f,ImGui::GetContentRegionAvail().x-controlHeight-ImGui::GetStyle().ItemSpacing.x));
        if(ImGui::Combo("##SafeAngles",&safeAngles,modes,3))Send(Action::SetSiteSafeAngles,static_cast<float>(safeAngles));
        ImGui::PopStyleVar();
        ImGui::SameLine();
        GameIconButton("##SafeAnglesHelp",nullptr,"i",localization::Tr("Safe angles - maximum permitted planned surface slope.\n\nNone: no slope limit is applied by this setting. Useful for steep embankments, excavations and unrestricted terrain planning.\n\nRoads: 16% / 9.09° maximum grade. Useful for road planning.\n\nVanilla: 75.36% / 37°, the reference slope limit for original terrain tools.\n\nExceeding the selected limit may prevent the Site from being saved or copied. This setting does not automatically flatten the terrain or guarantee that infrastructure can be built."),{controlHeight,controlHeight});
    };
    if(s.creatingSite) {
        ImGui::TextUnformatted(localization::Tr("New Site draft"));
        if(!panelOpen||panelMinimized)ImGui::TextWrapped("%s: %s",localization::Tr("Project"),s.projectContainerName);
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,{8.0f,6.0f});
        ImGui::SetNextItemWidth(std::max(1.0f,std::min(ImGui::GetContentRegionAvail().x*(2.0f/3.0f),ImGui::GetContentRegionAvail().x-ImGui::CalcTextSize(localization::Tr("Site name")).x-ImGui::GetStyle().ItemInnerSpacing.x)));
        if(ImGui::InputText(localization::Label("Site name").c_str(),draftNameBuffer,sizeof(draftNameBuffer)))
            SendProjectText(Action::SetDraftSiteName,0,draftNameBuffer);
        ImGui::PopStyleVar();
        nameTextEditing|=ImGui::IsItemActive();
        ImGui::TextUnformatted(localization::Tr("Shape"));
        const char* shapeNames[]={"Free draw","Square","Rectangle"};
        const bool canChangeShape=!plan.complete&&plan.pointCount<=1;
        const float shapeAvailable=ImGui::GetContentRegionAvail().x;
        const float shapeThird=(shapeAvailable-2.0f*ui_style_metrics::ModeGap)/3.0f;
        const bool shapesFit=std::all_of(std::begin(shapeNames),std::end(shapeNames),[&](const char* key){return ModeLabelWidth(localization::Tr(key))<=shapeThird;});
        const float shapeWidth=shapesFit?shapeThird:shapeAvailable;
        for(unsigned i=0;i<3;++i) {
            if(i&&shapesFit)ImGui::SameLine(0.0f,ui_style_metrics::ModeGap);
            const bool active=s.shapeMode==static_cast<SiteShapeMode>(i);
            ImGui::BeginDisabled(!canChangeShape);
            if(SelectedModeButton(localization::Label(shapeNames[i]).c_str(),active,{shapeWidth,28.0f}))Send(Action::SetShapeMode,static_cast<float>(i));
            ImGui::EndDisabled();
        }
        const bool gridSnapAvailable=s.terrainGridValid;
        const bool canSetGridSnap=gridSnapAvailable&&!plan.complete&&plan.pointCount==0;
        bool lockToGrid=s.lockToGrid;
        ImGui::BeginDisabled(!canSetGridSnap);
        if(ImGui::Checkbox(localization::Label("Lock to Grid").c_str(),&lockToGrid))Send(Action::SetGridSnap,lockToGrid?1.0f:0.0f);
        ImGui::EndDisabled();
        drawSafetyChecks();
        if(!plan.pointCount) {
            ImGui::Separator();
            if(s.shapeMode==SiteShapeMode::FreeDraw)ImGui::TextWrapped("%s",localization::Tr("Click boundary points in sequence. Click within 5 m of the first point, or choose Finish shape, to close the polygon."));
            else if(s.shapeMode==SiteShapeMode::Square)ImGui::TextWrapped("%s",localization::Tr("Click one corner, move the cursor to preview a map-aligned square, then click to set it."));
            else ImGui::TextWrapped("%s",localization::Tr("Click one corner, move the cursor to preview a map-aligned rectangle, then click the opposite corner."));
            if(ImGui::Button(localization::Label("Discard draft").c_str(),{ImGui::GetContentRegionAvail().x,30.0f}))Send(Action::CancelSiteDraft);
            ImGui::PopStyleVar();ImGui::PopStyleColor(4);
            ImGui::EndChild();
            RememberRect(&editorRect);editorRectValid=true;ImGui::End();return;
        }
    } else if(renameEditing) {
        ImGui::SetNextItemWidth(155.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,{8.0f,6.0f});
        const bool enterPressed=ImGui::InputText("##EditingSiteName",renameBuffer,sizeof(renameBuffer),ImGuiInputTextFlags_EnterReturnsTrue);
        ImGui::PopStyleVar();
        nameTextEditing|=ImGui::IsItemActive();
        SameLineIfFits(std::max(48.0f,LocalizedButtonWidth("Save")));
        const bool saveRename=ImGui::Button(localization::Label("Save").c_str(),{std::max(48.0f,LocalizedButtonWidth("Save")),26})||enterPressed;
        SameLineIfFits(std::max(54.0f,LocalizedButtonWidth("Cancel##CancelSiteRename")));
        const bool cancelRename=ImGui::Button(localization::Label("Cancel##CancelSiteRename").c_str(),{std::max(54.0f,LocalizedButtonWidth("Cancel##CancelSiteRename")),26});
        SameLineIfFits(ImGui::CalcTextSize(localization::Tr(ProjectStatusName(s.projectStatus))).x+ImGui::CalcTextSize("|  ").x);ImGui::Text("|  %s",localization::Tr(ProjectStatusName(s.projectStatus)));
        if(saveRename) {
            SendProjectText(Action::RenameSite,s.editingSiteId,renameBuffer);
            renameEditing=false;
        }
        if(cancelRename)renameEditing=false;
    } else {
        ImGui::SetWindowFontScale(1.35f);
        ImGui::TextWrapped("%s",s.selectedSiteName);
        SameLineIfFits(24.0f);
        bool renamePressed=false;
        if(siteRenameIcon) {
            const ImTextureRef icon(static_cast<ImTextureID>(reinterpret_cast<intptr_t>(siteRenameIcon)));
            ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,{0,0});
            ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize,0.0f);
            ImGui::PushStyleColor(ImGuiCol_Button,{0,0,0,0});
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered,{0,0,0,0});
            ImGui::PushStyleColor(ImGuiCol_ButtonActive,{0,0,0,0});
            const auto renameIconPos=ImGui::GetCursorScreenPos();
            const bool hovered=ImGui::IsMouseHoveringRect(renameIconPos,{renameIconPos.x+24.0f,renameIconPos.y+24.0f},true);
            renamePressed=ImGui::ImageButton("##RenameSelectedSite",icon,{24,24},{0,0},{1,1},hovered?ImVec4{1,1,1,1}:ImVec4{0.82f,0.82f,0.82f,1});
            ImGui::PopStyleColor(3);ImGui::PopStyleVar(2);
            if(hovered) NativeTooltip(localization::Tr("Rename Site"));
        } else renamePressed=ImGui::Button("R",{24,24});
        SameLineIfFits(ImGui::CalcTextSize(localization::Tr(ProjectStatusName(s.projectStatus))).x+ImGui::CalcTextSize("|  ").x);ImGui::Text("|  %s",localization::Tr(ProjectStatusName(s.projectStatus)));
        if(renamePressed) {
            strncpy_s(renameBuffer,s.selectedSiteName,_TRUNCATE);
            renameEditing=true;
        }
        ImGui::SetWindowFontScale(1.0f);
    }
    const float blueprintButtonHeight=std::max(30.0f,ImGui::GetFrameHeight());
    const float blueprintAvailable=ImGui::GetContentRegionAvail().x;
    const float blueprintHalf=(blueprintAvailable-blueprintButtonHeight-2*ImGui::GetStyle().ItemSpacing.x)*.5f;
    const float blueprintTextWidth=std::max(ImGui::CalcTextSize(localization::Tr("Duplicate Site"),nullptr,true).x,ImGui::CalcTextSize(localization::Tr("Save as Blueprint##Site"),nullptr,true).x)+2.0f*ImGui::GetStyle().FramePadding.x;
    const bool blueprintSameLine=blueprintHalf>=blueprintTextWidth;
    const float blueprintButtonWidth=blueprintSameLine?blueprintHalf:blueprintAvailable-blueprintButtonHeight-ImGui::GetStyle().ItemSpacing.x;
    ImGui::BeginDisabled(!plan.complete);
    if(ImGui::Button(localization::Label("Duplicate Site").c_str(),{std::max(1.0f,blueprintButtonWidth),blueprintButtonHeight}))RequestBlueprint(s,false,false);
    if(blueprintSameLine)ImGui::SameLine();
    if(ImGui::Button(localization::Label("Save as Blueprint##Site").c_str(),{std::max(1.0f,blueprintButtonWidth),blueprintButtonHeight}))RequestBlueprint(s,false,true);
    ImGui::EndDisabled();ImGui::SameLine();GameIconButton("##SiteBlueprintHelp",nullptr,"i##SiteBlueprintHelp",localization::Tr("Duplicate Site\nCreate an independent copy of this Site, including shape, dimensions, target heights and slope settings.\nPlace the copy in the same or a new Project.\n\nSave as Blueprint\nSave a reusable file for other maps, savegames or players.\nWork progress, vehicles and assigned facilities are not copied."),{blueprintButtonHeight,blueprintButtonHeight});
    if(blueprintUi.directDuplicate&&blueprintPicking){
        ImGui::TextWrapped("%s",localization::Tr("Left-click the terrain to create the planning."));
        if(ImGui::Button(localization::Label("Cancel map placement").c_str()))Send(Action::CancelPick);
    }
    if(!blueprintUi.duplicateMessage.empty())ImGui::TextWrapped("%s",localization::TrMessage(blueprintUi.duplicateMessage).c_str());
    if(!s.creatingSite)drawSafetyChecks();
    ImGui::Separator();
    Plan liveFootprintPlan{};
    const Plan* footprintPlan=&plan;
    if(s.creatingSite&&s.mode==PickMode::DrawSite&&s.cursorValid&&plan.pointCount==1
        &&s.shapeMode!=SiteShapeMode::FreeDraw) {
        Point corners[4]{};
        BuildTwoCornerShape(plan.points[0],SiteDrawingCursor(s),s.shapeMode,corners);
        liveFootprintPlan=plan;
        liveFootprintPlan.pointCount=4;
        for(unsigned i=0;i<4;++i)liveFootprintPlan.points[i]=corners[i];
        footprintPlan=&liveFootprintPlan;
    }
    ImGui::TextWrapped(localization::Tr("Bounds X/Z: %.1f x %.1f m  |  %.0f m2"),footprintPlan->Width(),footprintPlan->Depth(),footprintPlan->FootprintArea());
    const auto rectangleSize=precision_dimensions::MeasureRectangle(*footprintPlan);
    if(rectangleSize.rectangular)ImGui::TextWrapped(localization::Tr("Rectangle: %.3f x %.3f m | %.2f deg"),rectangleSize.length,rectangleSize.width,rectangleSize.degrees);
    ImGui::TextWrapped(localization::Tr("Sampled ground mean: %.2f m"),groundMean);
    const auto volume=(!s.creatingSite&&s.editorVolumesValid)?s.editorVolumes:Estimate(plan,s.terrainCellSize);
    coloredWrapped({0.55f,0.25f,0.10f,1},localization::Tr("Cut estimate: %.1f m3"),volume.cut);
    coloredWrapped({0.12f,0.43f,0.29f,1},localization::Tr("Fill estimate: %.1f m3"),volume.fill);
    const bool assignedCapacityKnown=s.assignedMachineReadingsValid;
    const bool useCurrentAllocation=!s.creatingSite&&s.projectStatus==ProjectStatus::Running&&s.editorAllocatedMachines>0;
    const double siteRateUnits=useCurrentAllocation?s.editorAllocatedRateUnits:s.assignedMachineRateUnits;
    const double ratePerUnitPerDay=VolumePerRateUnitPerSimulationHour*SimulationHoursPerInGameDay*ConstructionSpeedMultiplier();
    const double siteRateM3PerDay=siteRateUnits*ratePerUnitPerDay;
    if(!assignedCapacityKnown)ImGui::TextWrapped("%s",localization::Tr("Assigned capacity: reading unavailable"));
    else if(!s.assignedEligibleMachines)ImGui::TextWrapped("%s",localization::Tr("Assigned capacity: 0 m3/day (no eligible machines)"));
    else if(useCurrentAllocation) {
        ImGui::TextWrapped(localization::Tr("Project capacity: ~%.0f m3/day (%u machines)"),
            s.assignedMachineRateUnits*ratePerUnitPerDay,s.assignedEligibleMachines);
        ImGui::TextWrapped(localization::Tr("This Site allocation: ~%.0f m3/day (%u machines)"),
            siteRateM3PerDay,s.editorAllocatedMachines);
    } else ImGui::TextWrapped(localization::Tr("Assigned capacity: ~%.0f m3/day (%u machines)"),
        s.assignedMachineRateUnits*ratePerUnitPerDay,s.assignedEligibleMachines);
    if(!s.creatingSite&&s.projectStatus==ProjectStatus::Completed) {
        ImGui::TextWrapped("%s",localization::Tr("Estimated time: complete"));
    } else if(!assignedCapacityKnown||siteRateM3PerDay<=0.0) {
        ImGui::TextWrapped("%s",localization::Tr("Estimated time: unavailable"));
    } else {
        const double remainingM3=std::max(0.0,static_cast<double>(volume.cut)+volume.fill);
        const double days=remainingM3/siteRateM3PerDay;
        if(useCurrentAllocation)ImGui::TextWrapped(localization::Tr("Estimated time: ~%.1f in-game days (~%.0f m3/day current rate)"),days,siteRateM3PerDay);
        else ImGui::TextWrapped(localization::Tr("Estimated time: ~%.1f in-game days at full assigned capacity"),days);
    }
    if(ImGui::IsItemHovered())NativeTooltip(localization::Tr("Each point of a machine's displayed Speed/Level contributes 250 m3 per in-game day at 1x. The global speed multiplier scales this rate. Running Sites use their current allocation; other states assume all assigned capacity is available."));
    ImGui::Separator();
    const bool editable=(s.creatingSite)||(!s.creatingSite&&(s.projectStatus==ProjectStatus::Queued||s.projectStatus==ProjectStatus::Running||s.projectStatus==ProjectStatus::Waiting||s.projectStatus==ProjectStatus::Paused));
    const unsigned selectedPoint=std::min<unsigned>(s.selectedSitePoint,plan.pointCount-1);
    static float editHeight=0;
    static uint64_t seenEditorRevision=~uint64_t{0},seenEditorSite=~uint64_t{0};
    static unsigned seenEditorPoint=~0u;
    if(seenEditorRevision!=s.revision||seenEditorSite!=s.editingSiteId||seenEditorPoint!=selectedPoint) {
        editHeight=plan.points[selectedPoint].y;seenEditorRevision=s.revision;seenEditorSite=s.editingSiteId;seenEditorPoint=selectedPoint;
    }
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing,{4.0f,4.0f});
    ImGui::TextWrapped(localization::Tr("Points: %u / %zu (minimum spacing 5 m)"),static_cast<unsigned>(plan.pointCount),MaxSitePoints);
    const auto& input=ImGui::GetIO();
    const uint32_t selectedMask=s.selectedSitePointsMask;
    unsigned selectedCount=0;for(unsigned i=0;i<plan.pointCount;++i)if(selectedMask&(1u<<i))++selectedCount;
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,{6.0f,4.0f});
    ImGui::Text(localization::Tr("%u selected"),selectedCount);
    const float selectionRight=ImGui::GetCursorScreenPos().x+ImGui::GetContentRegionAvail().x;
    const float selectionAvailable=selectionRight-ImGui::GetItemRectMax().x-ImGui::GetStyle().ItemSpacing.x;
    const float selectionMin=3.0f*std::max({LocalizedButtonWidth("All"),LocalizedButtonWidth("None"),LocalizedButtonWidth("Invert")})+2.0f*ImGui::GetStyle().ItemSpacing.x;
    if(selectionAvailable>=selectionMin)ImGui::SameLine();
    const float selectionRowWidth=ImGui::GetContentRegionAvail().x;
    const bool selectionFits=selectionRowWidth>=selectionMin;
    const float actionWidth=selectionFits?(selectionRowWidth-2.0f*ImGui::GetStyle().ItemSpacing.x)/3.0f:selectionRowWidth;
    if(ImGui::Button(localization::Label("All").c_str(),{actionWidth,ImGui::GetFrameHeight()}))SendSitePointSelection(s.editingSiteId,plan.pointCount==MaxSitePoints?UINT32_MAX:((1u<<plan.pointCount)-1u),selectedPoint);
    if(selectionFits)ImGui::SameLine();
    if(ImGui::Button(localization::Label("None").c_str(),{actionWidth,ImGui::GetFrameHeight()}))SendSitePointSelection(s.editingSiteId,0,selectedPoint);
    if(selectionFits)ImGui::SameLine();
    if(ImGui::Button(localization::Label("Invert").c_str(),{actionWidth,ImGui::GetFrameHeight()}))SendSitePointSelection(s.editingSiteId,(plan.pointCount==MaxSitePoints?UINT32_MAX:((1u<<plan.pointCount)-1u))&~selectedMask,selectedPoint);
    const float pointRowHeight=ImGui::GetFrameHeight()+2.0f;
    const float pointListHeight=static_cast<float>(layoutPreferences.pointHeight);
    static int pointHeightStart=0;
    static float pointHeightMouse=0;
    const Plan& slopePlan=slopePreviewPlanValid?slopePreviewPlan:plan;
    ImGui::PushID(static_cast<int>(layoutEpoch));
    if(ImGui::BeginChild("##SitePointList",{ImGui::GetContentRegionAvail().x,pointListHeight},ImGuiChildFlags_Borders,ImGuiWindowFlags_None)) {
        unsigned hoveredPoint=MaxSitePoints;
        if(ImGui::BeginTable("##SitePointRows",4,ImGuiTableFlags_SizingFixedFit|ImGuiTableFlags_NoSavedSettings|ImGuiTableFlags_Resizable|ImGuiTableFlags_BordersInnerV|ImGuiTableFlags_ScrollX|ImGuiTableFlags_ScrollY,{0,std::max(40.0f,ImGui::GetContentRegionAvail().y)})) {
            ImGui::TableSetupColumn("##Selection",ImGuiTableColumnFlags_WidthFixed|ImGuiTableColumnFlags_NoResize,25.0f);
            ImGui::TableSetupColumn(localization::Tr("Point"),ImGuiTableColumnFlags_WidthFixed,static_cast<float>(layoutPreferences.columns[0]));
            ImGui::TableSetupColumn(localization::Tr("Height"),ImGuiTableColumnFlags_WidthFixed,static_cast<float>(layoutPreferences.columns[1]));
            ImGui::TableSetupColumn(localization::Tr("Slope to next"),ImGuiTableColumnFlags_WidthFixed,static_cast<float>(layoutPreferences.columns[2]));
            ImGui::TableSetupScrollFreeze(0,1);
            ImGui::TableHeadersRow();
            for(unsigned i=0;i<plan.pointCount;++i) {
                const bool selected=(selectedMask&(1u<<i))!=0;
                ImGui::TableNextRow(ImGuiTableRowFlags_None,pointRowHeight);
                ImGui::PushID(static_cast<int>(i));
                bool rowHovered=false;
                ImGui::TableNextColumn();
                bool checked=selected;
                if(ImGui::Checkbox("##selected",&checked))SendSitePointCommand(Action::SelectSitePoint,s.editingSiteId,i,{},true);
                rowHovered|=ImGui::IsItemHovered();
                ImGui::TableNextColumn();
                char label[256]{};sprintf_s(label,localization::Tr("Point %u  (%.1f, %.1f)"),i+1,slopePlan.points[i].x,slopePlan.points[i].z);
                ImGui::PushStyleColor(ImGuiCol_Header,{0,0,0,0});
                ImGui::PushStyleColor(ImGuiCol_HeaderHovered,{0,0,0,0});
                ImGui::PushStyleColor(ImGuiCol_HeaderActive,{0,0,0,0});
                if(ImGui::Selectable((std::string(label)+"###PointRow").c_str(),selected,ImGuiSelectableFlags_None,{0.0f,pointRowHeight}))SendSitePointCommand(Action::SelectSitePoint,s.editingSiteId,i,{},input.KeyShift);
                ImGui::PopStyleColor(3);
                rowHovered|=ImGui::IsItemHovered();
                ImGui::TableNextColumn();
                char heightLabel[32]{};sprintf_s(heightLabel,localization::Tr("%.2f m"),plan.points[i].y);
                const float textWidth=ImGui::CalcTextSize(heightLabel).x;
                ImGui::SetCursorPosX(ImGui::GetCursorPosX()+std::max(0.0f,ImGui::GetContentRegionAvail().x-textWidth-4.0f));
                ImGui::AlignTextToFramePadding();ImGui::TextUnformatted(heightLabel);
                rowHovered|=ImGui::IsItemHovered();
                ImGui::TableNextColumn();
                std::size_t next=0;
                const bool hasNext=slope_preview::NextPoint(i,slopePlan.pointCount,slopePlan.complete,next);
                const auto slope=slope_preview::SiteEdgeSlope(slopePlan,i,next);
                const auto slopeText=hasNext?(slope.valid?slope_preview::SlopeLabel(slope):std::string(localization::Tr("N/A"))):std::string("--");
                const ImVec4 slopeColor=!slope.valid?ImVec4{0.35f,0.30f,0.25f,1.0f}:
                    (slope.riseMeters>0.0?ImVec4{0.10f,0.40f,0.20f,1.0f}:
                    (slope.riseMeters<0.0?ImVec4{0.60f,0.28f,0.07f,1.0f}:ImVec4{0.20f,0.145f,0.105f,1.0f}));
                ImGui::AlignTextToFramePadding();ImGui::TextColored(slopeColor,"%s",slopeText.c_str());
                rowHovered|=ImGui::IsItemHovered();
                if(ImGui::IsItemHovered()&&slope.valid) {
                    const auto details=slope_preview::EdgeLabel(i,next,slope)+localization::Tr(" | Rise: ")+slope_preview::SignedValue(slope.riseMeters)+localization::Tr(" m")
                        +localization::Tr(" | Horizontal: ")+slope_preview::SignedValue(slope.horizontalMeters)+localization::Tr(" m");
                    NativeTooltip(details.c_str());
                }
                if(rowHovered)hoveredPoint=i;
                ImGui::TableSetBgColor(ImGuiTableBgTarget_RowBg0,rowHovered?IM_COL32(229,194,150,255)
                    :(selected?IM_COL32(213,172,119,255):IM_COL32(0,0,0,0)));
                ImGui::PopID();
            }
            const auto* table=ImGui::GetCurrentTable();
            if(table){
                // Fixed-width columns in a horizontally scrolling table retain
                // their requested widths even when the viewport clips them.
                // Observe actual requests (drag or native double-click auto-fit).
                for(int i=1;i<4;++i){
                    const float width=table->Columns[i].WidthRequest;
                    if(width>0.0f&&std::isfinite(width)){
                        const int pixels=static_cast<int>(std::lround(std::clamp(width,1.0f,32768.0f)));
                        auto& saved=layoutPreferences.columns[static_cast<size_t>(i-1)];
                        if(saved!=pixels){saved=pixels;layoutDirty=true;}
                    }
                }
            }
            ImGui::EndTable();
        }
        if(hoveredPoint==MaxSitePoints)hoveredPoint=HoveredSiteMapPoint(s);
        SetHoveredSitePoint(s.creatingSite?0:s.editingSiteId,hoveredPoint);
        RememberTableRect(&sitePointListRect,&sitePointListRectValid,ImGui::GetWindowPos(),ImGui::GetWindowSize());
    }
    ImGui::EndChild();ImGui::PopID();
    const ImVec2 splitterPos=ImGui::GetCursorScreenPos();
    const float splitterWidth=ImGui::GetContentRegionAvail().x;
    ImGui::InvisibleButton("##PointTableHeight",{splitterWidth,12.0f});
    if(ImGui::IsItemActivated()){pointHeightStart=layoutPreferences.pointHeight;pointHeightMouse=ImGui::GetIO().MousePos.y;}
    if(ImGui::IsItemActive()&&ImGui::IsMousePosValid()){
        const int next=ui_layout::ResizePointTable(pointHeightStart,ImGui::GetIO().MousePos.y-pointHeightMouse);
        if(next!=layoutPreferences.pointHeight){layoutPreferences.pointHeight=next;layoutDirty=true;}
    }
    if(ImGui::IsItemHovered())NativeTooltip(localization::Tr("Drag to resize the point table."));
    auto* splitterDraw=ImGui::GetWindowDrawList();
    const float center=splitterPos.x+splitterWidth*0.5f;
    for(float y:{4.0f,8.0f})splitterDraw->AddLine({center-15,splitterPos.y+y},{center+15,splitterPos.y+y},IM_COL32(143,111,76,255),1.5f);
    disabledWrapped(localization::Tr("Shift-click toggles individual points."));
    ImGui::AlignTextToFramePadding();ImGui::TextUnformatted(localization::Tr("Grid controls"));ImGui::SameLine();
    const float gridInfoSize=InfoIconDiameter();
    GameIconButton("##GridControlsHelp",nullptr,"i##GridControlsHelp",localization::Tr("grid.controls.help"),{gridInfoSize,gridInfoSize});
    ImGui::Checkbox(localization::Label("Show slope on grid").c_str(),&showSlopeOnGrid);
    if(ImGui::IsItemHovered())NativeTooltip(localization::Tr("Planned edge slope in point order, in degrees and percent. Map labels include height difference. Overlapping map labels are hidden; all edges remain in the point list."));
    const bool historyPendingDrag=GeometryDragPending();
    const bool historyAvailable=editable&&s.mode==PickMode::None&&!historyPendingDrag;
    auto sendHistory=[&](Action action){
        Command command{};command.action=action;command.generation=s.generation;
        command.projectId=s.creatingSite?0:s.editingSiteId;command.expectedRevision=s.revision;
        command.expectedNamedProjectId=s.selectedNamedProjectId;Enqueue(command);
    };
    SameLineIfFits(LocalizedButtonWidth("Undo")+ImGui::GetStyle().ItemSpacing.x+LocalizedButtonWidth("Redo"));
    ImGui::BeginGroup();
    ImGui::BeginDisabled(!historyAvailable||!s.canUndoSiteGeometry);
    if(ImGui::Button(localization::Label("Undo").c_str()))sendHistory(Action::UndoSiteGeometry);
    ImGui::EndDisabled();
    if(ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))NativeTooltip(localization::Tr("Planning history for this open Site only. No terrain work is undone. History resets when the editor closes or work starts."));
    ImGui::SameLine();ImGui::BeginDisabled(!historyAvailable||!s.canRedoSiteGeometry);
    if(ImGui::Button(localization::Label("Redo").c_str()))sendHistory(Action::RedoSiteGeometry);
    ImGui::EndDisabled();
    if(ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))NativeTooltip(localization::Tr("Planning history for this open Site only. No terrain work is undone. History resets when the editor closes or work starts."));
    ImGui::EndGroup();
    ImGui::BeginDisabled(!s.canApplyUniformRamp||!historyAvailable);
    if(ImGui::Button(localization::Label(dimensionsOpen?"Close Dimensions Editor":"Dimensions Editor...").c_str())){dimensionsOpen=!dimensionsOpen;dimensionsMinimized=false;if(dimensionsOpen)++dimensionsOpenSerial;}
    ImGui::EndDisabled();
    SameLineIfFits(LocalizedButtonWidth(slopeEditorExpanded?"Close Slope Editor":"Slope Editor..."));
    ImGui::BeginDisabled(!editable||!plan.complete||plan.pointCount<3);
    if(ImGui::Button(localization::Label(slopeEditorExpanded?"Close Slope Editor":"Slope Editor...").c_str())) {
        slopeEditorExpanded=!slopeEditorExpanded;
        if(slopeEditorExpanded) {
            rampSelected=false;rampInitialized=false;
            slopeFrom=static_cast<int>(selectedPoint)+1;
            slopeTo=static_cast<int>((selectedPoint+1u)%plan.pointCount)+1;
            slopeInDegrees=false;
            const auto& a=plan.points[static_cast<unsigned>(slopeFrom-1)];
            const auto& b=plan.points[static_cast<unsigned>(slopeTo-1)];
            const auto measured=slope_preview::Measure(a.x,a.y,a.z,b.x,b.y,b.z);
            slopeRequest=measured.valid?measured.percent:0.0;displayedPointGeometry=site_edit_history::Capture(plan,0,0);
        }
    }
    ImGui::EndDisabled();
    SameLineIfFits(LocalizedButtonWidth(sectionOpen?"Close Terrain Cross Section":"Terrain Cross Section..."));ImGui::BeginDisabled(!plan.complete);
    if(ImGui::Button(localization::Label(sectionOpen?"Close Terrain Cross Section":"Terrain Cross Section...").c_str())){sectionOpen=!sectionOpen;sectionMinimized=false;}
    ImGui::EndDisabled();
    if(plan.customSlopes)ImGui::TextWrapped("%s",localization::Tr("Point heights: virtual crown plane (custom side slopes)"));
    auto loadRampInputs=[&](){
        if(!rampInitialized||rampFrom<1||rampToward<1||rampFrom>plan.pointCount||rampToward>plan.pointCount||rampFrom==rampToward){rampFrom=static_cast<int>(selectedPoint)+1;rampToward=static_cast<int>((selectedPoint+1u)%plan.pointCount)+1;}
        rampAlong=0.0;rampCross=0.0;rampCustom=bool(plan.customSlopes);rampEdges={};customPreviewRevision=~uint64_t{0};
        displayedRampProfile=plan.customSlopes;displayedRampPointCount=plan.pointCount;displayedRampGeometry=site_edit_history::Capture(plan,0,0);
        if(plan.customSlopes){
            const auto& m=*plan.customSlopes;for(unsigned i=0;i<plan.pointCount;++i)rampEdges[i]=m.requested[i]*100.0;
        }
        inward_slope::Plane plane{};
        if(inward_slope::PlaneFromPlan(plan,plane)){
            const auto direction=inward_slope::XZ(plan.points[static_cast<unsigned>(rampToward-1)])-inward_slope::XZ(plan.points[static_cast<unsigned>(rampFrom-1)]);
            const auto u=direction*(1.0/custom_slopes::Len(direction));
            rampAlong=custom_slopes::Dot(plane.gradient,u);rampCross=custom_slopes::Dot(plane.gradient,{-u.z,u.x});
            if(rampDegrees){rampAlong=std::atan(rampAlong)*180.0/3.141592653589793;rampCross=std::atan(rampCross)*180.0/3.141592653589793;}else{rampAlong*=100.0;rampCross*=100.0;}
        }
    };
    if(slopeEditorExpanded){
        if(!s.canApplyUniformRamp)rampSelected=false;
        ImGui::Separator();
        const float infoSize=InfoIconDiameter();
        const auto slopeTabs=EqualModeButtons({"Point Slope Editor","Ramp Editor"},infoSize+ImGui::GetStyle().ItemSpacing.x);
        if(SelectedModeButton(localization::Label("Point Slope Editor").c_str(),!rampSelected,slopeTabs.Size())&&rampSelected)rampSelected=false;
        ImGui::SameLine();
        GameIconButton("##PointSlopeEditorHelp",nullptr,"i##PointSlopeEditorHelp",localization::Tr("Set a precise slope between two different planning points.\nFrom P keeps its current target height. To P is adjusted.\nPositive values rise; negative values descend; 0 is level.\nUse percent or degrees. All other point heights stay unchanged.\nApply Slope updates the plan, not the terrain."),{infoSize,infoSize});
        slopeTabs.Next(1);
        ImGui::BeginDisabled(!rampSelected&&(!s.canApplyUniformRamp||!historyAvailable));
        if(SelectedModeButton(localization::Label("Ramp Editor").c_str(),rampSelected,slopeTabs.Size())&&!rampSelected){rampSelected=true;if(!rampInitialized){loadRampInputs();rampInitialized=true;}}
        ImGui::EndDisabled();
        ImGui::SameLine();
        GameIconButton("##RampEditorHelp",nullptr,"i##RampEditorHelp",localization::Tr("Build ramps, sloping platforms, embankments and cuttings.\n\nAnchor P: fixes the selected point at its current target height.\nToward P: sets the direction of the longitudinal slope.\nLongitudinal slope: rises or falls along Anchor -> Toward.\nTransverse slope: rises or falls across that direction.\nUse positive or negative values; 0 makes that axis level.\nPercent or degrees: e.g. 3% rises 3 m per 100 m horizontally.\n\nCustom side slopes: set the inward grade for individual outer edges\nfrom existing terrain at the edge to the planned crown (top surface).\nUse positive magnitudes for cut or fill; 0 keeps the original transition.\nGentler slopes generally need more space and leave a smaller crown.\n\nPreview: green = crown (or standard ramp plane); brown = slope area.\nBlue L and purple T show the virtual plane slopes, not terrain sections.\nApply Ramp updates the plan in one Undo step; no terrain is moved."),{infoSize,infoSize});
    }
    if(slopeEditorExpanded&&rampSelected) {
        if(displayedRampProfile!=plan.customSlopes||displayedRampPointCount!=plan.pointCount||!displayedRampGeometry||!site_edit_history::Same(*displayedRampGeometry,site_edit_history::Capture(plan,0,0)))loadRampInputs();
        ImGui::Separator();ImGui::TextWrapped("%s",localization::Tr("Ramp Editor (anchor height fixed; all other heights change)"));
        PrecisionPointPair("Anchor P##Ramp","Toward P##Ramp","###Anchor P##Ramp","###Toward P##Ramp",&rampFrom,&rampToward);
        auto switchUnit=[&](bool degrees){
            if(rampDegrees==degrees)return;
            auto convert=[&](double v){double ratio=0.0;if(!uniform_ramp::Ratio(v,rampDegrees?uniform_ramp::Unit::Degrees:uniform_ramp::Unit::Percent,&ratio))return std::numeric_limits<double>::quiet_NaN();
                return degrees?std::atan(ratio)*180.0/3.14159265358979323846:ratio*100.0;};
            rampAlong=convert(rampAlong);rampCross=convert(rampCross);for(double& grade:rampEdges)grade=convert(grade);rampDegrees=degrees;
        };
        const auto rampUnits=EqualModeButtons({"Percent (%)##Ramp","Degrees##Ramp"});
        if(SelectedModeButton(localization::Label("Percent (%)##Ramp").c_str(),!rampDegrees,rampUnits.Size()))switchUnit(false);
        rampUnits.Next(1);if(SelectedModeButton(localization::Label("Degrees##Ramp").c_str(),rampDegrees,rampUnits.Size()))switchUnit(true);
        PrecisionStepRow("Longitudinal slope##Ramp",localization::Tr("Longitudinal slope##Ramp"),&rampAlong,0.1);
        PrecisionStepRow("Transverse slope##Ramp",localization::Tr("Transverse slope##Ramp"),&rampCross,0.1);
        const bool validIndices=rampFrom>=1&&rampToward>=1&&rampFrom<=plan.pointCount&&rampToward<=plan.pointCount;
        const auto ramp=validIndices?uniform_ramp::Calculate(plan,static_cast<unsigned>(rampFrom-1),static_cast<unsigned>(rampToward-1),rampAlong,rampCross,rampDegrees?uniform_ramp::Unit::Degrees:uniform_ramp::Unit::Percent):uniform_ramp::Result{};
        if(ramp.valid){
            ImGui::TextWrapped(localization::Tr("Longitudinal slope: %+.2f%% | Transverse slope: %+.2f%%"),ramp.alongPercent,ramp.crossPercent);
            ImGui::TextWrapped(localization::Tr("Heights: %.2f to %.2f m"),ramp.minHeight,ramp.maxHeight);
            if(ImGui::IsItemHovered())NativeTooltip(localization::Tr("Preview only. Anchor height stays fixed. All point heights are updated together only on Apply Ramp."));
            if(ramp.positiveCrossPoint)ImGui::TextWrapped(localization::Tr("Positive transverse slope toward P%u side"),ramp.positiveCrossPoint);
            else if(ramp.negativeCrossPoint)ImGui::TextWrapped(localization::Tr("Positive transverse slope away from P%u side"),ramp.negativeCrossPoint);
            if(ImGui::IsItemHovered())NativeTooltip(localization::Tr("Positive transverse slope is perpendicular to Anchor -> Toward: (-dZ,+dX) in world X/Z. Longitudinal and transverse slopes are independent grades."));
            if(plan.safeAngles!=SafeAnglesMode::None){const double limit=plan.safeAngles==SafeAnglesMode::Roads?MaxRoadGrade:VanillaTerrainReferenceGrade;
                if(MaximumSurfaceGrade(ramp.plan)>limit+1e-6)coloredWrapped({0.67f,0.15f,0.12f,1.0f},"%s",localization::Tr("Warning: planned surface exceeds Safe angles limit."));}
        } else coloredWrapped({0.67f,0.15f,0.12f,1.0f},"%s",localization::Tr("Invalid ramp direction, slope or target height."));
        ImGui::Checkbox(localization::Label("Custom side slopes##Ramp").c_str(),&rampCustom);
        ImGui::SameLine();const float sideInfoSize=InfoIconDiameter();
        GameIconButton("##CustomSideSlopesHelp",nullptr,"i##CustomSideSlopesHelp",localization::Tr("Create individual slopes along the outer edges of an embankment\nor cutting. Each value sets the inward grade toward the crown.\nUse positive magnitudes for cut or fill; 0 keeps the original transition.\nGentler slopes generally need more space; steeper slopes need less.\nThe crown can be flat or inclined independently.\nConflicting edge slopes cannot be applied."),{sideInfoSize,sideInfoSize});
        custom_slopes::Grades requestedGrades{};bool sideInputsValid=true;
        if(rampCustom){
            ImGui::TextWrapped("%s",localization::Tr("Point heights define the virtual crown plane. Selected outer edges are the feet. Set each inward grade; 0 uses the original edge transition."));
            for(unsigned i=0;i<plan.pointCount;++i){
                char edgeLabel[128]{};sprintf_s(edgeLabel,"P%u - P%u (%s)###CustomSide%u",i+1,(i+1)%plan.pointCount+1,rampDegrees?localization::Tr("deg"):"%",i);
                ImGui::PushID(static_cast<int>(i));
                PrecisionStepRow("CustomSide",edgeLabel,&rampEdges[i],rampDegrees?0.1:1.0);
                ImGui::PopID();
                double ratio=0;if(!uniform_ramp::Ratio(rampEdges[i],rampDegrees?uniform_ramp::Unit::Degrees:uniform_ramp::Unit::Percent,&ratio)||ratio<0)sideInputsValid=false;
                else requestedGrades[i]=ratio;
            }
            const bool anySide=std::any_of(requestedGrades.begin(),requestedGrades.end(),[](double grade){return grade>0;});
            if(!sideInputsValid)coloredWrapped({0.67f,0.15f,0.12f,1.0f},"%s",localization::Tr("Enter non-negative finite edge slopes."));
            else if(ramp.valid&&anySide){
                if(customPreviewRevision!=s.revision||customPreviewFrom!=rampFrom||customPreviewToward!=rampToward||customPreviewAlong!=rampAlong||customPreviewCross!=rampCross||customPreviewDegrees!=rampDegrees||customPreviewGrades!=requestedGrades){
                    customPreview=custom_slopes::Calculate(plan,static_cast<unsigned>(rampFrom-1),static_cast<unsigned>(rampToward-1),rampAlong,rampCross,rampDegrees?uniform_ramp::Unit::Degrees:uniform_ramp::Unit::Percent,requestedGrades);
                    customPreviewRevision=s.revision;customPreviewFrom=rampFrom;customPreviewToward=rampToward;customPreviewAlong=rampAlong;customPreviewCross=rampCross;customPreviewDegrees=rampDegrees;customPreviewGrades=requestedGrades;
                }
                sideInputsValid=customPreview.status==custom_slopes::Status::Ok;
                if(sideInputsValid){
                    const double crownArea=customPreview.plan.customSlopes->crownArea;
                    const double footprintArea=std::abs(custom_slopes::Area(customPreview.plan.customSlopes->polygon));
                    ImGui::TextWrapped(localization::Tr("Crown area before default edge transitions: %.1f m2"),crownArea);
                    if(footprintArea>0.0)ImGui::TextWrapped(localization::Tr("Crown: %.2f%% of footprint (very narrow areas may be subpixel in plan view)."),100.0*crownArea/footprintArea);
                    DrawRampDiagram(customPreview.plan,static_cast<unsigned>(rampFrom-1),static_cast<unsigned>(rampToward-1),ramp);
                    if(plan.safeAngles!=SafeAnglesMode::None){const double limit=plan.safeAngles==SafeAnglesMode::Roads?MaxRoadGrade:VanillaTerrainReferenceGrade;
                        if(MaximumSurfaceGrade(customPreview.plan)>limit+1e-6)coloredWrapped({0.67f,0.15f,0.12f,1.0f},"%s",localization::Tr("Warning: planned surface exceeds Safe angles limit."));}
                }else ImGui::TextWrapped("%s",localization::Tr(custom_slopes::Message(customPreview.status)));
            }
        }
        if(ramp.valid&&sideInputsValid&&!std::any_of(requestedGrades.begin(),requestedGrades.end(),[](double grade){return grade>0;}))
            DrawRampDiagram(ramp.plan,static_cast<unsigned>(rampFrom-1),static_cast<unsigned>(rampToward-1),ramp);
        if(sectionOpen&&ramp.valid&&sideInputsValid){
            const bool anySide=std::any_of(requestedGrades.begin(),requestedGrades.end(),[](double grade){return grade>0;});
            sectionOtherPreview=anySide?customPreview.plan:ramp.plan;sectionOtherPreviewValid=true;sectionOtherPreviewName="Ramp Editor preview";
            sectionDirectionFrom=static_cast<unsigned>(rampFrom-1);sectionDirectionToward=static_cast<unsigned>(rampToward-1);
        }
        ImGui::BeginDisabled(!ramp.valid||!sideInputsValid||!s.canApplyUniformRamp||!historyAvailable);
        if(ImGui::Button(localization::Label("Apply Ramp").c_str())){
            Command command{};command.action=Action::SetUniformRamp;command.generation=s.generation;
            command.projectId=s.creatingSite?0:s.editingSiteId;command.expectedRevision=s.revision;command.expectedNamedProjectId=s.selectedNamedProjectId;
            command.pointIndex=static_cast<unsigned>(rampFrom-1);command.slopeTargetIndex=static_cast<unsigned>(rampToward-1);
            command.slopeDegrees=rampDegrees;command.slopeValue=rampAlong;command.rampCrossValue=rampCross;command.rampSideGrades=requestedGrades;Enqueue(command);
        }
        ImGui::EndDisabled();SameLineIfFits(ImGui::CalcTextSize(localization::Tr("One Undo step")).x);ImGui::TextDisabled("%s",localization::Tr("One Undo step"));ImGui::Separator();
    }
    if(slopeEditorExpanded&&!rampSelected) {
        const auto actualGeometry=site_edit_history::Capture(plan,0,0);
        if(!displayedPointGeometry||!site_edit_history::Same(*displayedPointGeometry,actualGeometry)){
            slopeFrom=std::clamp(slopeFrom,1,static_cast<int>(plan.pointCount));slopeTo=std::clamp(slopeTo,1,static_cast<int>(plan.pointCount));
            if(slopeTo==slopeFrom)slopeTo=slopeFrom%plan.pointCount+1;
            const auto& a=plan.points[static_cast<unsigned>(slopeFrom-1)];const auto& b=plan.points[static_cast<unsigned>(slopeTo-1)];
            const auto measured=slope_preview::Measure(a.x,a.y,a.z,b.x,b.y,b.z);slopeRequest=measured.valid?(slopeInDegrees?measured.degrees:measured.percent):0.0;displayedPointGeometry=actualGeometry;
        }
        ImGui::Separator();
        ImGui::TextWrapped("%s",localization::Tr("Point slope (only target height changes)"));
        PrecisionPointPair("From P","To P","###From P","###To P",&slopeFrom,&slopeTo);
        const int pointCount=static_cast<int>(plan.pointCount);
        const bool indicesValid=slopeFrom>=1&&slopeFrom<=pointCount&&slopeTo>=1&&slopeTo<=pointCount;
        const auto slopeUnits=EqualModeButtons({"Percent (%)","Degrees"});
        if(SelectedModeButton(localization::Label("Percent (%)").c_str(),!slopeInDegrees,slopeUnits.Size())) {
            if(slopeInDegrees) {
                if(std::isfinite(slopeRequest)&&std::abs(slopeRequest)<90.0)
                    slopeRequest=100.0*std::tan(slopeRequest*3.14159265358979323846/180.0);
                else slopeRequest=std::numeric_limits<double>::quiet_NaN();
            }
            slopeInDegrees=false;
        }
        slopeUnits.Next(1);if(SelectedModeButton(localization::Label("Degrees").c_str(),slopeInDegrees,slopeUnits.Size())) {
            if(!slopeInDegrees&&std::isfinite(slopeRequest))slopeRequest=std::atan(slopeRequest/100.0)*180.0/3.14159265358979323846;
            slopeInDegrees=true;
        }
        // The separate label must share the framed input's text baseline.
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted(localization::Tr("Slope"));
        SameLineIfFits(125.0f);
        PrecisionStepDouble("SlopeRequest",&slopeRequest,0.1,ImGui::GetContentRegionAvail().x);
        const auto result=indicesValid?precision_slope::Calculate(plan,static_cast<unsigned>(slopeFrom-1),static_cast<unsigned>(slopeTo-1),slopeRequest,
            slopeInDegrees?precision_slope::Unit::Degrees:precision_slope::Unit::Percent):precision_slope::Result{};
        if(result.valid) {
            if(sectionOpen&&terrain_section::AdjustPoint(plan,static_cast<unsigned>(slopeTo-1),result.targetHeight,&sectionOtherPreview)==custom_slopes::Status::Ok){sectionOtherPreviewValid=true;sectionOtherPreviewName="Point Slope Editor preview";}
            ImGui::TextWrapped(localization::Tr("P%d: %.3f m -> P%d: %.3f m | %.2f m horizontal"),slopeFrom,static_cast<double>(plan.points[static_cast<unsigned>(slopeFrom-1)].y),slopeTo,static_cast<double>(result.targetHeight),result.horizontalMeters);
            ImGui::TextWrapped(localization::Tr(u8"Result: %+.2f%% / %+.2f° | Rise: %+.3f m"),result.percent,result.degrees,result.riseMeters);
            DrawPointSlopeDiagram(result,plan.points[static_cast<unsigned>(slopeFrom-1)].y,slopeFrom,slopeTo);
            if(plan.safeAngles!=SafeAnglesMode::None) {
                Plan candidate=plan;candidate.points[static_cast<unsigned>(slopeTo-1)].y=result.targetHeight;candidate.RefreshBounds();
                const auto customStatus=custom_slopes::Rebuild(candidate);
                if(customStatus!=custom_slopes::Status::Ok)ImGui::TextWrapped("%s",localization::Tr(custom_slopes::Message(customStatus)));
                const double limit=plan.safeAngles==SafeAnglesMode::Roads?MaxRoadGrade:VanillaTerrainReferenceGrade;
                if(MaximumSurfaceGrade(candidate)>limit+1e-6)coloredWrapped({0.67f,0.15f,0.12f,1.0f},"%s",localization::Tr("Warning: planned surface exceeds Safe angles limit."));
            }
        } else coloredWrapped({0.67f,0.15f,0.12f,1.0f},"%s",localization::Tr("Invalid points, slope or target height."));
        const bool pendingDrag=GeometryDragPending();
        ImGui::BeginDisabled(!editable||!result.valid||pendingDrag||s.mode!=PickMode::None);
        if(ImGui::Button(localization::Label("Apply Slope").c_str())) {
            Command command{};command.action=Action::SetPrecisionSlope;command.generation=s.generation;
            command.projectId=s.creatingSite?0:s.editingSiteId;command.expectedRevision=s.revision;
            command.expectedNamedProjectId=s.selectedNamedProjectId;command.pointIndex=static_cast<unsigned>(slopeFrom-1);
            command.slopeTargetIndex=static_cast<unsigned>(slopeTo-1);command.slopeDegrees=slopeInDegrees;command.slopeValue=slopeRequest;
            Enqueue(command);
        }
        ImGui::EndDisabled();
        SameLineIfFits(ImGui::CalcTextSize(localization::Tr("Negative = downhill")).x);ImGui::TextDisabled("%s",localization::Tr("Negative = downhill"));
        ImGui::Separator();
    }
    ImGui::PopStyleVar();
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing,{4.0f,4.0f});
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,{10.0f,5.0f});
    const float heightControlHeight=ImGui::GetFrameHeight();
    ImGui::AlignTextToFramePadding();ImGui::TextUnformatted(localization::Tr("Height (m)"));
    SameLineIfFits(24.0f+92.0f+24.0f+heightControlHeight+3.0f*ImGui::GetStyle().ItemSpacing.x);
    const float heightStep=input.KeyCtrl?10.0f:1.0f;
    auto applyHeight=[&](float height){SendSitePointValue(s.editingSiteId,selectedPoint,height);};
    auto adjustHeight=[&](float delta){SendSitePointValue(s.editingSiteId,selectedPoint,delta,true,input.KeyShift);};
    ImGui::BeginDisabled(!editable||!selectedCount);
    if(ImGui::Button("-##DecreasePointHeight",{24.0f,heightControlHeight})){editHeight-=heightStep;adjustHeight(-heightStep);}
    ImGui::SameLine();ImGui::SetNextItemWidth(92.0f);
    const bool changed=ImGui::InputFloat("##SitePointHeight",&editHeight,0,0,"%.2f",ImGuiInputTextFlags_EnterReturnsTrue);
    targetHeightEditing=ImGui::IsItemActive();nameTextEditing|=targetHeightEditing;
    if(changed)applyHeight(editHeight);
    if(ImGui::IsItemDeactivatedAfterEdit())applyHeight(editHeight);
    ImGui::SameLine();if(ImGui::Button("+##IncreasePointHeight",{24.0f,heightControlHeight})){editHeight+=heightStep;adjustHeight(heightStep);}
    ImGui::SameLine();
    GameIconButton("##TargetHeightHelp",nullptr,"i",localization::Tr("Click −/+ to adjust by 1 m. Hold Ctrl for 10 m.\nHold Shift while clicking −/+ to adjust every point in the shape.\nShift-click points to toggle them in the selection.\nHeight entry and map sampling affect selected points; −/+ preserve their height differences."),{heightControlHeight,heightControlHeight});
    SameLineIfFits(std::max(128.0f,LocalizedButtonWidth("Sample selected"))+heightControlHeight+ImGui::GetStyle().ItemSpacing.x);
    if(ImGui::Button(localization::Label("Sample selected").c_str(),{std::max(128.0f,ImGui::CalcTextSize(localization::Tr("Sample selected")).x+2.0f*ImGui::GetStyle().FramePadding.x),heightControlHeight}))SendPickCommand(Action::SampleSiteTarget,s);
    ImGui::EndDisabled();ImGui::SameLine();
    GameIconButton("##SampleSelectedHelp",nullptr,"i##SampleSelectedHelp",localization::Tr("Select one or more planning points, click Sample selected, then click the terrain to sample its height.\nAll selected points receive that height as their target height.\nOnly the terrain height is sampled, not the shape or geometry of the Site.\nSampling changes the plan, not the terrain. Active earthworks are paused for editing."),{heightControlHeight,heightControlHeight});
    ImGui::PopStyleVar();
    const bool finishedShape=plan.complete;
    if(s.creatingSite) {
        if(s.shapeMode==SiteShapeMode::FreeDraw) {
            ImGui::BeginDisabled(plan.pointCount<3||finishedShape);
            if(ImGui::Button(localization::Label("Finish shape").c_str(),{ImGui::GetContentRegionAvail().x,30.0f}))Send(Action::FinishSite);
            ImGui::EndDisabled();
        }
    }
    const bool geometryEditable=editable&&finishedShape;
    ImGui::BeginDisabled(!geometryEditable);
    const float pointActionsAvailable=ImGui::GetContentRegionAvail().x;
    const float half=(pointActionsAvailable-ImGui::GetStyle().ItemSpacing.x)*0.5f;
    const bool pointActionsFit=half>=std::max(LocalizedButtonWidth("Add point on next edge"),LocalizedButtonWidth("Remove selected point"));
    if(ImGui::Button(localization::Label("Add point on next edge").c_str(),{pointActionsFit?half:pointActionsAvailable,28.0f}))SendSitePointCommand(Action::AddSitePoint,s.editingSiteId,selectedPoint);
    if(pointActionsFit)ImGui::SameLine();
    if(ImGui::Button(localization::Label("Remove selected point").c_str(),{ImGui::GetContentRegionAvail().x,28.0f}))SendSitePointCommand(Action::RemoveSitePoint,s.editingSiteId,selectedPoint);
    ImGui::EndDisabled();
    ImGui::PopStyleVar();
    if(s.creatingSite) {
        const bool draftInvalid=s.siteDraftError[0]!=0;
        if(draftInvalid) {
            ImGui::PushStyleColor(ImGuiCol_Text,{0.67f,0.15f,0.12f,1.0f});
            ImGui::TextWrapped("%s",localization::TrMessage(s.siteDraftError).c_str());
            ImGui::PopStyleColor();
        }
        if(showActionError) {
            ImGui::PushStyleColor(ImGuiCol_Text,{0.67f,0.15f,0.12f,1.0f});
            ImGui::TextWrapped("%s",localization::TrMessage(s.siteActionError).c_str());
            ImGui::PopStyleColor();
        }
        ImGui::BeginDisabled(draftInvalid);
        if(ImGui::Button(localization::Label("Save Site").c_str(),{ImGui::GetContentRegionAvail().x,32}))SendProjectText(Action::ConfirmProject,0,draftNameBuffer);
        ImGui::EndDisabled();
        if(ImGui::Button(localization::Label("Discard draft").c_str(),{ImGui::GetContentRegionAvail().x,30}))Send(Action::CancelSiteDraft);
    } else {
        const bool finished=s.projectStatus==ProjectStatus::Completed;
        if(finished)disabledWrapped(localization::Tr("Finished Sites cannot be edited."));
        else if(s.projectStatus==ProjectStatus::Running||s.projectStatus==ProjectStatus::Waiting)disabledWrapped(localization::Tr("Editing the target will pause this Site; review terrain before resuming."));
        else if(s.projectStatus==ProjectStatus::Paused&&s.projectNeedsReview)ImGui::TextWrapped("%s",localization::Tr("This Site needs terrain review before work can resume."));
        if(s.siteActionError[0]) {
            ImGui::PushStyleColor(ImGuiCol_Text,{0.67f,0.15f,0.12f,1.0f});
            ImGui::TextWrapped("%s",localization::TrMessage(s.siteActionError).c_str());
            ImGui::PopStyleColor();
        }
        if(!finished) {
            Action workAction=Action::StartProject;
            const char* workLabel="Start";
            bool workEnabled=s.assignedFacilityCount!=0;
            if(s.projectStatus==ProjectStatus::Running||s.projectStatus==ProjectStatus::Waiting) {
                workAction=Action::PauseProject;workLabel="Pause";workEnabled=true;
            } else if(s.projectStatus==ProjectStatus::Paused) {
                workAction=s.projectNeedsReview?Action::ReviewResumeProject:Action::ResumeProject;
                workLabel=s.projectNeedsReview?"Review and resume":"Resume";workEnabled=s.assignedFacilityCount!=0;
            }
            if(!workEnabled) {
                ImGui::PushStyleColor(ImGuiCol_Text,{0.67f,0.15f,0.12f,1.0f});
                ImGui::TextWrapped("%s",s.assignedFacilityCount
                    ?localization::Tr("Assigned facility readings are unavailable. Try again when the building can be read.")
                    :localization::Tr("Assign an Earthworks facility to this Project before starting or resuming this Site."));
                ImGui::PopStyleColor();
            }
            ImGui::BeginDisabled(!workEnabled);
            if(ImGui::Button(localization::Label(workLabel).c_str(),{ImGui::GetContentRegionAvail().x,32.0f}))SendProjectAction(workAction,s.editingSiteId);
            ImGui::EndDisabled();
        }
        if(ImGui::Button(localization::Label("Close editor").c_str(),{ImGui::GetContentRegionAvail().x,32}))Send(Action::CloseSiteEditor);
    }
    ImGui::PopStyleVar(2);ImGui::PopStyleColor(4);
    ImGui::EndChild();
    RememberRect(&editorRect);editorRectValid=true;ImGui::End();
}
void DrawSiteEditorPaper(ImVec2 pos,ImVec2 size,bool headerOnly)
{
    auto* draw=ImGui::GetWindowDrawList();
    if(!panelPaper||!panelPaperWidth||!panelPaperHeight) {
        if(!headerOnly)draw->AddRectFilled(pos,{pos.x+size.x,pos.y+size.y},IM_COL32(232,220,197,255),12.0f);
        draw->AddRectFilled(pos,{pos.x+size.x,pos.y+size.y},IM_COL32(150,60,55,255),12.0f,
            headerOnly?ImDrawFlags_RoundCornersAll:ImDrawFlags_RoundCornersTop);
        return;
    }
    const ImTextureRef texture(static_cast<ImTextureID>(reinterpret_cast<intptr_t>(panelPaper)));
    const ImVec2 headerUv0{52.0f/panelPaperWidth,20.0f/panelPaperHeight};
    const ImVec2 headerUv1{605.0f/panelPaperWidth,63.0f/panelPaperHeight};
    if(headerOnly)draw->AddImageRounded(texture,pos,{pos.x+size.x,pos.y+size.y},headerUv0,headerUv1,IM_COL32_WHITE,12.0f,ImDrawFlags_RoundCornersAll);
    else {
        const ImVec2 bodyUv0{52.0f/panelPaperWidth,63.0f/panelPaperHeight};
        const ImVec2 bodyUv1{605.0f/panelPaperWidth,698.0f/panelPaperHeight};
        draw->AddImageRounded(texture,pos,{pos.x+size.x,pos.y+size.y},bodyUv0,bodyUv1,IM_COL32_WHITE,12.0f,ImDrawFlags_RoundCornersBottom);
        draw->AddImageRounded(texture,pos,{pos.x+size.x,pos.y+52.0f},headerUv0,headerUv1,IM_COL32_WHITE,12.0f,ImDrawFlags_RoundCornersTop);
    }
}
void CleanupTarget() { if (target) { target->Release(); target=nullptr; } }
void LoadPanelPaper()
{
    if(panelPaper || !device) return;
    wchar_t executable[MAX_PATH]{};
    const auto length=GetModuleFileNameW(nullptr,executable,MAX_PATH);
    if(!length || length>=MAX_PATH) return;
    std::wstring path(executable,length);
    const auto slash=path.find_last_of(L"\\/");
    if(slash==std::wstring::npos) return;
    path.resize(slash+1);
    path+=L"media_soviet\\menu\\strip.png";
    const auto init=CoInitializeEx(nullptr,COINIT_MULTITHREADED);
    if(FAILED(init) && init!=RPC_E_CHANGED_MODE) return;
    const bool uninitialize=SUCCEEDED(init);
    Microsoft::WRL::ComPtr<IWICImagingFactory> factory;
    Microsoft::WRL::ComPtr<IWICBitmapDecoder> decoder;
    Microsoft::WRL::ComPtr<IWICBitmapFrameDecode> frame;
    Microsoft::WRL::ComPtr<IWICFormatConverter> converter;
    HRESULT hr=CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&factory));
    if(SUCCEEDED(hr)) hr=factory->CreateDecoderFromFilename(path.c_str(),nullptr,GENERIC_READ,WICDecodeMetadataCacheOnDemand,&decoder);
    if(SUCCEEDED(hr)) hr=decoder->GetFrame(0,&frame);
    if(SUCCEEDED(hr)) hr=factory->CreateFormatConverter(&converter);
    if(SUCCEEDED(hr)) hr=converter->Initialize(frame.Get(),GUID_WICPixelFormat32bppRGBA,WICBitmapDitherTypeNone,nullptr,0,WICBitmapPaletteTypeCustom);
    UINT width=0,height=0;
    if(SUCCEEDED(hr)) hr=converter->GetSize(&width,&height);
    std::vector<BYTE> pixels;
    if(SUCCEEDED(hr) && width && height && static_cast<uint64_t>(width)*height<=16'000'000) {
        pixels.resize(static_cast<size_t>(width)*height*4);
        hr=converter->CopyPixels(nullptr,width*4,static_cast<UINT>(pixels.size()),pixels.data());
    } else if(SUCCEEDED(hr)) hr=E_INVALIDARG;
    if(SUCCEEDED(hr)) {
        D3D11_TEXTURE2D_DESC desc{};
        desc.Width=width; desc.Height=height; desc.MipLevels=1; desc.ArraySize=1;
        desc.Format=DXGI_FORMAT_R8G8B8A8_UNORM; desc.SampleDesc.Count=1;
        desc.Usage=D3D11_USAGE_IMMUTABLE; desc.BindFlags=D3D11_BIND_SHADER_RESOURCE;
        D3D11_SUBRESOURCE_DATA data{}; data.pSysMem=pixels.data(); data.SysMemPitch=width*4;
        Microsoft::WRL::ComPtr<ID3D11Texture2D> texture;
        hr=device->CreateTexture2D(&desc,&data,&texture);
        if(SUCCEEDED(hr)) hr=device->CreateShaderResourceView(texture.Get(),nullptr,&panelPaper);
        if(SUCCEEDED(hr)) { panelPaperWidth=width; panelPaperHeight=height; }
    }
    if(uninitialize) CoUninitialize();
    if(FAILED(hr)) host->log("earthworks  native parchment texture unavailable; using color fallback");
}
void DrawPanelPaper(bool headerOnly)
{
    const auto pos=ImGui::GetWindowPos(),size=ImGui::GetWindowSize();
    auto* draw=ImGui::GetWindowDrawList();
    if(!panelPaper || !panelPaperWidth || !panelPaperHeight) {
        draw->AddRectFilled(pos,{pos.x+size.x,pos.y+size.y},IM_COL32(232,220,197,255),12.0f);
        draw->AddRectFilled(pos,{pos.x+size.x,pos.y+52.0f},IM_COL32(150,60,55,255),12.0f,ImDrawFlags_RoundCornersTop);
        return;
    }
    const ImTextureRef texture(static_cast<ImTextureID>(reinterpret_cast<intptr_t>(panelPaper)));
    const ImVec2 uv0{52.0f/panelPaperWidth,20.0f/panelPaperHeight};
    const ImVec2 uv1{605.0f/panelPaperWidth,(headerOnly?63.0f:698.0f)/panelPaperHeight};
    draw->AddImageRounded(texture,pos,{pos.x+size.x,pos.y+size.y},uv0,uv1,IM_COL32_WHITE,12.0f,ImDrawFlags_RoundCornersAll);
}
void LoadGameUiIcon(const wchar_t* filename,ID3D11ShaderResourceView** output)
{
    if(!device||!output||*output)return;
    wchar_t executable[MAX_PATH]{};
    const auto length=GetModuleFileNameW(nullptr,executable,MAX_PATH);
    if(!length||length>=MAX_PATH)return;
    std::wstring path(executable,length);
    const auto slash=path.find_last_of(L"\\/");
    if(slash==std::wstring::npos)return;
    path.resize(slash+1);path+=L"media_soviet\\editor\\";path+=filename;
    const auto init=CoInitializeEx(nullptr,COINIT_MULTITHREADED);
    if(FAILED(init)&&init!=RPC_E_CHANGED_MODE)return;
    const bool uninitialize=SUCCEEDED(init);
    Microsoft::WRL::ComPtr<IWICImagingFactory> factory;
    Microsoft::WRL::ComPtr<IWICBitmapDecoder> decoder;
    Microsoft::WRL::ComPtr<IWICBitmapFrameDecode> frame;
    Microsoft::WRL::ComPtr<IWICFormatConverter> converter;
    HRESULT hr=CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&factory));
    if(SUCCEEDED(hr))hr=factory->CreateDecoderFromFilename(path.c_str(),nullptr,GENERIC_READ,WICDecodeMetadataCacheOnDemand,&decoder);
    if(SUCCEEDED(hr))hr=decoder->GetFrame(0,&frame);
    if(SUCCEEDED(hr))hr=factory->CreateFormatConverter(&converter);
    if(SUCCEEDED(hr))hr=converter->Initialize(frame.Get(),GUID_WICPixelFormat32bppRGBA,WICBitmapDitherTypeNone,nullptr,0,WICBitmapPaletteTypeCustom);
    UINT width=0,height=0;
    if(SUCCEEDED(hr))hr=converter->GetSize(&width,&height);
    std::vector<BYTE> pixels;
    if(SUCCEEDED(hr)&&width&&height&&static_cast<uint64_t>(width)*height<=1'000'000) {
        pixels.resize(static_cast<size_t>(width)*height*4);
        hr=converter->CopyPixels(nullptr,width*4,static_cast<UINT>(pixels.size()),pixels.data());
    } else if(SUCCEEDED(hr))hr=E_INVALIDARG;
    if(SUCCEEDED(hr)) {
        D3D11_TEXTURE2D_DESC desc{};
        desc.Width=width;desc.Height=height;desc.MipLevels=1;desc.ArraySize=1;desc.Format=DXGI_FORMAT_R8G8B8A8_UNORM;
        desc.SampleDesc.Count=1;desc.Usage=D3D11_USAGE_IMMUTABLE;desc.BindFlags=D3D11_BIND_SHADER_RESOURCE;
        D3D11_SUBRESOURCE_DATA data{};data.pSysMem=pixels.data();data.SysMemPitch=width*4;
        Microsoft::WRL::ComPtr<ID3D11Texture2D> texture;
        hr=device->CreateTexture2D(&desc,&data,&texture);
        if(SUCCEEDED(hr))hr=device->CreateShaderResourceView(texture.Get(),nullptr,output);
    }
    if(uninitialize)CoUninitialize();
    if(FAILED(hr))host->log("earthworks  native Site row icon unavailable: %ls",filename);
}
void LoadSiteRowIcons()
{
    LoadGameUiIcon(L"button_cancel.png",&siteCancelIcon);
    LoadGameUiIcon(L"button_rename.png",&siteRenameIcon);
    LoadGameUiIcon(L"button_view_cancel.png",&siteHideIcon);
    LoadGameUiIcon(L"button_view.png",&siteShowIcon);
    LoadGameUiIcon(L"status_waiting.png",&siteStatusWaitingIcon);
    LoadGameUiIcon(L"status_ok.png",&siteStatusCompletedIcon);
    LoadGameUiIcon(L"sort_up.png",&siteMoveUpIcon);
    LoadGameUiIcon(L"sort_down.png",&siteMoveDownIcon);
    LoadGameUiIcon(L"button_plus.png",&projectNewIcon);
    LoadGameUiIcon(L"trash.png",&projectDeleteIcon);
    LoadGameUiIcon(L"icon_gears.png",&settingsIcon);
}
void LoadGameCursorArt()
{
    if(gameCursorArt || !device) return;
    wchar_t executable[MAX_PATH]{};
    const auto length=GetModuleFileNameW(nullptr,executable,MAX_PATH);
    if(!length || length>=MAX_PATH) return;
    std::wstring path(executable,length);
    const auto slash=path.find_last_of(L"\\/");
    if(slash==std::wstring::npos) return;
    path.resize(slash+1);path+=L"media_soviet\\editor\\cursor.png";
    const auto init=CoInitializeEx(nullptr,COINIT_MULTITHREADED);
    if(FAILED(init)&&init!=RPC_E_CHANGED_MODE) return;
    const bool uninitialize=SUCCEEDED(init);
    Microsoft::WRL::ComPtr<IWICImagingFactory> factory;
    Microsoft::WRL::ComPtr<IWICBitmapDecoder> decoder;
    Microsoft::WRL::ComPtr<IWICBitmapFrameDecode> frame;
    Microsoft::WRL::ComPtr<IWICFormatConverter> converter;
    HRESULT hr=CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&factory));
    if(SUCCEEDED(hr))hr=factory->CreateDecoderFromFilename(path.c_str(),nullptr,GENERIC_READ,WICDecodeMetadataCacheOnDemand,&decoder);
    if(SUCCEEDED(hr))hr=decoder->GetFrame(0,&frame);
    if(SUCCEEDED(hr))hr=factory->CreateFormatConverter(&converter);
    if(SUCCEEDED(hr))hr=converter->Initialize(frame.Get(),GUID_WICPixelFormat32bppRGBA,WICBitmapDitherTypeNone,nullptr,0,WICBitmapPaletteTypeCustom);
    UINT width=0,height=0;
    if(SUCCEEDED(hr))hr=converter->GetSize(&width,&height);
    std::vector<BYTE> pixels;
    if(SUCCEEDED(hr)&&width&&height&&static_cast<uint64_t>(width)*height<=1'000'000) {
        pixels.resize(static_cast<size_t>(width)*height*4);
        hr=converter->CopyPixels(nullptr,width*4,static_cast<UINT>(pixels.size()),pixels.data());
    } else if(SUCCEEDED(hr))hr=E_INVALIDARG;
    if(SUCCEEDED(hr)) {
        D3D11_TEXTURE2D_DESC desc{};
        desc.Width=width;desc.Height=height;desc.MipLevels=1;desc.ArraySize=1;desc.Format=DXGI_FORMAT_R8G8B8A8_UNORM;
        desc.SampleDesc.Count=1;desc.Usage=D3D11_USAGE_IMMUTABLE;desc.BindFlags=D3D11_BIND_SHADER_RESOURCE;
        D3D11_SUBRESOURCE_DATA data{};data.pSysMem=pixels.data();data.SysMemPitch=width*4;
        Microsoft::WRL::ComPtr<ID3D11Texture2D> texture;
        hr=device->CreateTexture2D(&desc,&data,&texture);
        if(SUCCEEDED(hr))hr=device->CreateShaderResourceView(texture.Get(),nullptr,&gameCursorArt);
        if(SUCCEEDED(hr)){gameCursorArtWidth=width;gameCursorArtHeight=height;}
    }
    if(uninitialize)CoUninitialize();
    if(FAILED(hr))host->log("earthworks  game cursor art unavailable; native cursor remains unchanged");
}
void DrawGameCursorArt()
{
    const auto pos=ImGui::GetIO().MousePos;
    const bool finite=std::isfinite(pos.x)&&std::isfinite(pos.y);
    const auto point=finite?MAKELPARAM(static_cast<int>(pos.x),static_cast<int>(pos.y)):LPARAM{};
    const bool overPanel=finite&&CursorOverEarthworksUi(point);
    if(!overPanel||GetForegroundWindow()!=gameWindow) {
        if(systemCursorHiddenForPanel&&cursorToRestore)SetCursor(cursorToRestore);
        systemCursorHiddenForPanel=false;cursorToRestore=nullptr;return;
    }
    if(!gameCursorArt)return;
    if(!systemCursorHiddenForPanel) {
        if(HCURSOR cursor=GetCursor())cursorToRestore=cursor;
        SetCursor(nullptr);systemCursorHiddenForPanel=true;
    }
    const float width=32.0f,height=width*static_cast<float>(gameCursorArtHeight)/std::max(1u,gameCursorArtWidth);
    const ImTextureRef texture(static_cast<ImTextureID>(reinterpret_cast<intptr_t>(gameCursorArt)));
    ImGui::GetForegroundDrawList()->AddImage(texture,{pos.x-2.0f,pos.y-2.0f},{pos.x+width-2.0f,pos.y+height-2.0f},
        ImVec2(0,0),ImVec2(1,1),IM_COL32_WHITE);
}
bool CreateTarget(IDXGISwapChain* swap)
{
    ID3D11Texture2D* buffer=nullptr;
    if (FAILED(swap->GetBuffer(0,__uuidof(ID3D11Texture2D),reinterpret_cast<void**>(&buffer)))) return false;
    const auto hr=device->CreateRenderTargetView(buffer,nullptr,&target); buffer->Release(); return SUCCEEDED(hr);
}
bool Initialize(IDXGISwapChain* swap)
{
    DXGI_SWAP_CHAIN_DESC desc{};
    if (FAILED(swap->GetDesc(&desc)) || !desc.OutputWindow || !IsWindowVisible(desc.OutputWindow)) return false;
    DWORD pid=0; GetWindowThreadProcessId(desc.OutputWindow,&pid);
    if (pid!=GetCurrentProcessId()) return false;
    if (FAILED(swap->GetDevice(__uuidof(ID3D11Device),reinterpret_cast<void**>(&device)))) return false;
    device->GetImmediateContext(&context); gameWindow=desc.OutputWindow;
    gui=ImGui::CreateContext(); ImGui::SetCurrentContext(gui);
    auto& io=ImGui::GetIO(); io.IniFilename=nullptr; io.LogFilename=nullptr;
    io.ConfigFlags|=ImGuiConfigFlags_NoMouseCursorChange;
    ImFontConfig fontConfig{};
    fontConfig.PixelSnapH=true;
    fontConfig.Flags|=ImFontFlags_NoLoadError;
    wchar_t windowsDirectory[MAX_PATH]{};
    const UINT windowsLength=GetWindowsDirectoryW(windowsDirectory,MAX_PATH);
    ImFont* gameFont=nullptr;
    if(windowsLength && windowsLength<MAX_PATH) {
        // Select the first system font with full coverage, or the best available one.
        static const ImWchar ranges[]={0x0020,0x00FF,0x0100,0x017F,0x0370,0x052F,0x2000,0x206F,0x2190,0x21FF,0x2200,0x22FF,0};
        const wchar_t* fontFiles[]={L"\\Fonts\\arial.ttf",L"\\Fonts\\segoeui.ttf",L"\\Fonts\\tahoma.ttf"};
        const wchar_t* emphasisFiles[]={L"\\Fonts\\arialbd.ttf",L"\\Fonts\\seguisb.ttf",L"\\Fonts\\tahomabd.ttf"};
        auto loadSystemFont=[&](const wchar_t* file)->ImFont*{
            std::wstring fontPath(windowsDirectory,windowsLength);
            fontPath+=file;
            const DWORD attributes=GetFileAttributesW(fontPath.c_str());
            if(attributes==INVALID_FILE_ATTRIBUTES||(attributes&FILE_ATTRIBUTE_DIRECTORY)!=0)return nullptr;
            const int pathLength=WideCharToMultiByte(CP_ACP,0,fontPath.c_str(),-1,nullptr,0,nullptr,nullptr);
            if(pathLength<=0)return nullptr;
            std::string ansiPath(static_cast<size_t>(pathLength),'\0');
            if(WideCharToMultiByte(CP_ACP,0,fontPath.c_str(),-1,ansiPath.data(),pathLength,nullptr,nullptr)<=0)return nullptr;
            return io.Fonts->AddFontFromFileTTF(ansiPath.c_str(),16.0f,&fontConfig,ranges);
        };
        size_t bestCoverage=0,bestFontIndex=0;
        for(size_t fontIndex=0;fontIndex<std::size(fontFiles);++fontIndex){
            ImFont* candidate=loadSystemFont(fontFiles[fontIndex]);
            if(!candidate)continue;
            size_t coverage=0;
            for(const auto codepoint:required_ui_glyphs::codepoints)
                if(candidate->IsGlyphInFont(static_cast<ImWchar>(codepoint)))++coverage;
            if(!gameFont||coverage>bestCoverage){gameFont=candidate;bestCoverage=coverage;bestFontIndex=fontIndex;}
            if(coverage==required_ui_glyphs::count)break;
        }
        if(gameFont){
            ImFont* emphasis=loadSystemFont(emphasisFiles[bestFontIndex]);
            if(emphasis&&std::all_of(std::begin(required_ui_glyphs::codepoints),std::end(required_ui_glyphs::codepoints),[&](unsigned cp){return emphasis->IsGlyphInFont(static_cast<ImWchar>(cp));}))selectedModeFont=emphasis;
        }
    }
    if(!gameFont) { fontConfig.SizePixels=16.0f; gameFont=io.Fonts->AddFontDefault(&fontConfig); }
    io.FontDefault=gameFont;
    // Check once at startup. A missing font never disables planning or changes language.
    size_t missingGlyphs=0;
    for(const auto codepoint:required_ui_glyphs::codepoints)
        if(!gameFont||!gameFont->IsGlyphInFont(static_cast<ImWchar>(codepoint)))++missingGlyphs;
    if(missingGlyphs)host->log("earthworks UI font has %u missing catalog glyphs; rendering may use replacement characters",static_cast<unsigned>(missingGlyphs));
    ImGui::StyleColorsLight();
    auto& style=ImGui::GetStyle();
    const ImVec4 ink{0.22f,0.16f,0.12f,1.0f},paper{0.91f,0.85f,0.74f,1.0f};
    const ImVec4 paperDark{0.76f,0.65f,0.49f,1.0f},oxblood{0.40f,0.10f,0.09f,1.0f};
    // Keep control text on the fixed dark-ink color; selected/pressed surfaces
    // stay light enough for it to remain readable.
    const ImVec4 red{0.82f,0.57f,0.48f,1.0f},redLight{0.89f,0.70f,0.60f,1.0f};
    style.Colors[ImGuiCol_Text]=ink;
    style.Colors[ImGuiCol_TextDisabled]={0.43f,0.36f,0.28f,1.0f};
    style.Colors[ImGuiCol_WindowBg]=paper;
    style.Colors[ImGuiCol_ChildBg]={0.88f,0.81f,0.69f,0.55f};
    style.Colors[ImGuiCol_Border]={0.36f,0.25f,0.16f,0.85f};
    style.Colors[ImGuiCol_FrameBg]={0.96f,0.92f,0.83f,1.0f};
    style.Colors[ImGuiCol_FrameBgHovered]={1.0f,0.97f,0.89f,1.0f};
    style.Colors[ImGuiCol_FrameBgActive]={0.99f,0.91f,0.76f,1.0f};
    style.Colors[ImGuiCol_TitleBg]=oxblood;
    style.Colors[ImGuiCol_TitleBgActive]=red;
    style.Colors[ImGuiCol_TitleBgCollapsed]=oxblood;
    style.Colors[ImGuiCol_Button]=paperDark;
    style.Colors[ImGuiCol_ButtonHovered]=redLight;
    style.Colors[ImGuiCol_ButtonActive]=red;
    style.Colors[ImGuiCol_Header]=paperDark;
    style.Colors[ImGuiCol_HeaderHovered]=redLight;
    style.Colors[ImGuiCol_HeaderActive]=red;
    style.Colors[ImGuiCol_Tab]=paperDark;
    style.Colors[ImGuiCol_TabHovered]=redLight;
    style.Colors[ImGuiCol_TabSelected]=red;
    style.Colors[ImGuiCol_TabSelectedOverline]=oxblood;
    style.Colors[ImGuiCol_TabDimmed]=paperDark;
    style.Colors[ImGuiCol_TabDimmedSelected]=paper;
    style.Colors[ImGuiCol_CheckMark]=oxblood;
    style.Colors[ImGuiCol_SliderGrab]=red;
    style.Colors[ImGuiCol_SliderGrabActive]=oxblood;
    style.Colors[ImGuiCol_Separator]={0.45f,0.32f,0.21f,0.55f};
    style.Colors[ImGuiCol_ScrollbarBg]={0.67f,0.56f,0.42f,0.30f};
    style.Colors[ImGuiCol_ScrollbarGrab]=paperDark;
    style.Colors[ImGuiCol_ScrollbarGrabHovered]=redLight;
    style.Colors[ImGuiCol_ScrollbarGrabActive]=red;
    style.WindowPadding={14,12}; style.FramePadding={10,5}; style.ItemSpacing={8,7};
    style.WindowRounding=12; style.ChildRounding=8; style.FrameRounding=6; style.TabRounding=6; style.GrabRounding=5;
    style.WindowBorderSize=1; style.FrameBorderSize=1;
    LoadPanelPaper();
    LoadSiteRowIcons();
    LoadGameCursorArt();
    if (!ImGui_ImplWin32_Init(gameWindow) || !ImGui_ImplDX11_Init(device,context)) return false;
    SetLastError(0);
    originalWndProc=reinterpret_cast<WNDPROC>(SetWindowLongPtrW(gameWindow,GWLP_WNDPROC,reinterpret_cast<LONG_PTR>(WindowProc)));
    if (!originalWndProc) return false;
    gameChain=swap;
    gameUnderlayInstalled=InstallGameUnderlay(host);
    host->log("earthworks  native UI terrain underlay %s",gameUnderlayInstalled?"installed":"unavailable; using foreground fallback");
    host->log("earthworks  overlay initialized hwnd=%p",gameWindow);
    return true;
}
void Render(IDXGISwapChain* swap)
{
    std::lock_guard<std::recursive_mutex> lock(guiMutex);
    auto* previous=ImGui::GetCurrentContext();
    if (!gameChain && !Initialize(swap)) { ImGui::SetCurrentContext(previous); return; }
    if (swap!=gameChain) { ImGui::SetCurrentContext(previous); return; }
    ImGui::SetCurrentContext(gui);
    if (!target && !CreateTarget(swap)) { ImGui::SetCurrentContext(previous); return; }
    ImGui_ImplDX11_NewFrame(); ImGui_ImplWin32_NewFrame(); ImGui::NewFrame();
    const auto& io=ImGui::GetIO();
    const auto& snapshot=ReadSnapshot();
    ConsumeBlueprintResults(snapshot);
    const bool ready=snapshot.ready&&!snapshot.terrainMismatchWarning;
    const bool sameWorld=frameGeneration==snapshot.generation;
    if(!ready||!sameWorld){
        blueprintOpen=false;
        focusProjects=focusNewSite=focusLibrary=false;
    }
    frameGeneration=snapshot.generation;
    // The game must receive the release of its menu click.
    const auto request=terrainTools::TakeRequest(ready&&sameWorld&&!popupRectValid,io.MouseDown[0],snapshot.selectedNamedProjectId!=0);
    switch(request) {
    case terrainTools::Request::NewSite: {
        const auto action=terrainTools::DraftButton(snapshot.siteEditorOpen,snapshot.creatingSite,editorMinimized);
        focusNewSite=action!=terrainTools::DraftAction::Hide;
        if(action==terrainTools::DraftAction::Hide)Send(Action::HideSiteDraft);
        if(action==terrainTools::DraftAction::Open)Send(Action::NewSite);
        break;
    }
    case terrainTools::Request::ShowProjects:
    case terrainTools::Request::Projects:
        panelOpen=!terrainTools::ShouldClose(request,panelOpen,panelMinimized);
        panelMinimized=false;
        focusProjects=panelOpen;
        break;
    case terrainTools::Request::Library:
        if(terrainTools::ShouldClose(request,blueprintOpen,blueprintMinimized))CloseBlueprintLibrary();
        else OpenBlueprintLibrary();
        break;
    case terrainTools::Request::None:
        break;
    }
    const bool blueprintTool=blueprintUi.directDuplicate?snapshot.siteEditorOpen:blueprintOpen;
    placementWindowsMinimized=ui_layout::PlacementCollapse(blueprintTool,ready,snapshot.mode==PickMode::BlueprintReference,static_cast<bool>(snapshot.blueprintPreview));
    ImGui::GetBackgroundDrawList()->PushClipRect({65,85},{io.DisplaySize.x,io.DisplaySize.y-90},true);
    previewLinesUnderlay=gameUnderlayInstalled;
    DrawPreview(snapshot);
    if(slopePreviewPlanValid)DrawSlopeLabels(snapshot,slopePreviewPlan);
    previewLinesUnderlay=false;
    DrawBlueprintMapPreview(snapshot);
    DrawSectionMap(snapshot);
    ImGui::GetBackgroundDrawList()->PopClipRect();
    DrawInterface(snapshot);
    dismissProjectDialog=false;
    DrawLauncher(snapshot, io.DisplaySize);
    terrainTools::PublishWindows(ready,panelOpen,snapshot.siteEditorOpen,snapshot.creatingSite,blueprintOpen);
    if(layoutDirty&&!io.MouseDown[0])CommitLayout();
    // Persistent, non-interactive warning independent of panel selection/minimize.
    if(snapshot.ready&&snapshot.sharedWriterUncertain&&io.DisplaySize.x>40&&io.DisplaySize.y>80){
        const float width=std::min(640.0f,io.DisplaySize.x-24.0f);
        const float wrap=width-24.0f;
        const char* warningText=localization::Tr("Earthworks: native Open/Close failed. All Earthworks writes withheld; safe writer state not established in this session.");
        const auto textSize=ImGui::CalcTextSize(warningText,nullptr,false,wrap);
        const ImVec2 pos{(io.DisplaySize.x-width)*0.5f,90.0f};
        auto* draw=ImGui::GetForegroundDrawList();
        draw->AddRectFilled(pos,{pos.x+width,pos.y+textSize.y+20.0f},IM_COL32(105,29,25,245),6.0f);
        draw->AddText(ImGui::GetFont(),ImGui::GetFontSize(),{pos.x+12.0f,pos.y+10.0f},IM_COL32(255,245,230,255),warningText,nullptr,wrap);
    }
    if(placementWindowsMinimized&&snapshot.blueprintRequest==snapshot.blueprintPreviewRequest
       &&snapshot.blueprintRequest!=0&&!snapshot.blueprintSuccess&&!snapshot.blueprintMessage.empty()){
        const float width=std::min(640.0f,io.DisplaySize.x-24.0f);
        if(width>24.0f){
            const char* text=localization::Tr(snapshot.blueprintMessage.c_str());
            const float wrap=width-24.0f;
            const auto extent=ImGui::CalcTextSize(text,nullptr,false,wrap);
            const ImVec2 pos{(io.DisplaySize.x-width)*0.5f,std::max(90.0f,io.DisplaySize.y-110.0f-extent.y)};
            auto* draw=ImGui::GetForegroundDrawList();
            draw->AddRectFilled(pos,{pos.x+width,pos.y+extent.y+20.0f},IM_COL32(105,29,25,245),6.0f);
            draw->AddText(ImGui::GetFont(),ImGui::GetFontSize(),{pos.x+12.0f,pos.y+10.0f},IM_COL32(255,245,230,255),text,nullptr,wrap);
        }
    }
    DrawGameCursorArt();
    if(snapshot.mode==PickMode::None) pickCancelledByEscape=false;
    const bool canPick=ready&&!popupRectValid&&!pickCancelledByEscape;
    const bool sitePick=canPick&&snapshot.mode==PickMode::None&&!snapshot.siteEditorOpen&&!snapshot.creatingSite&&CursorOnVisibleSite(snapshot);
    const bool toolVisible=snapshot.mode==PickMode::BlueprintReference ? placementWindowsMinimized
        : (snapshot.mode==PickMode::InspectBuilding||snapshot.mode==PickMode::Sample)
            ? panelOpen&&!panelMinimized : snapshot.siteEditorOpen;
    areaPickCapture=canPick&&toolVisible&&snapshot.mode!=PickMode::None;
    mapPickCapture=areaPickCapture||sitePick;
    const bool focused=GetForegroundWindow()==gameWindow;
    mouseCapture=focused && io.WantCaptureMouse && (snapshot.ready || warningRectValid);
    keyboardCapture=focused && (targetHeightEditing||nameTextEditing||settingsDistanceEditing) && PlanningWindowOpen();
    if (!(GetAsyncKeyState(VK_LBUTTON)&0x8000)) leftRelease=false;
    // Leave cursor shape and visibility entirely to the game window procedure.
    ImGui::GetIO().MouseDrawCursor=false;
    ClearInputLatches();
    ImGui::Render();
    ID3D11RenderTargetView* oldTarget=nullptr; ID3D11DepthStencilView* oldDepth=nullptr;
    context->OMGetRenderTargets(1,&oldTarget,&oldDepth);
    context->OMSetRenderTargets(1,&target,nullptr);
    ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
    context->OMSetRenderTargets(1,&oldTarget,oldDepth);
    if (oldTarget) oldTarget->Release(); if (oldDepth) oldDepth->Release();
    // Do not retain a back-buffer reference between frames. Native resizes can
    // proceed without intercepting ResizeBuffers or chaining its Steam hook.
    CleanupTarget();
    ImGui::SetCurrentContext(previous);
}
HRESULT STDMETHODCALLTYPE Present(IDXGISwapChain* swap,UINT interval,UINT flags)
{
    if (presentDepth) {
        IDXGISwapChain1* next=nullptr;
        if (FAILED(swap->QueryInterface(__uuidof(IDXGISwapChain1),reinterpret_cast<void**>(&next)))) return S_OK;
        DXGI_PRESENT_PARAMETERS p{}; const auto hr=next->Present1(interval,flags,&p); next->Release(); return hr;
    }
    ++presentDepth;
    try { if (!(flags & DXGI_PRESENT_TEST)) {Render(swap);DispatchBlueprintFileJob();} }
    catch (...) { panelOpen=false; mouseCapture=false; keyboardCapture=false; leftRelease=false; mapPickCapture=false; escapeCapture=false; host->log("earthworks  overlay exception; input released"); }
    const auto hr=originalPresent(swap,interval,flags);
    --presentDepth; return hr;
}
bool PatchSlot(void** slot,void* replacement,void** original)
{
    DWORD protect=0;
    if (!VirtualProtect(slot,sizeof(void*),PAGE_READWRITE,&protect)) return false;
    *original=*slot; *slot=replacement;
    DWORD ignored=0; VirtualProtect(slot,sizeof(void*),protect,&ignored); return true;
}
using CreateDeviceFn = decltype(&D3D11CreateDeviceAndSwapChain);
CreateDeviceFn originalCreate = nullptr;
HRESULT WINAPI CreateDevice(IDXGIAdapter* adapter,D3D_DRIVER_TYPE type,HMODULE software,UINT flags,
    const D3D_FEATURE_LEVEL* levels,UINT levelCount,UINT sdk,const DXGI_SWAP_CHAIN_DESC* desc,
    IDXGISwapChain** swap,ID3D11Device** dev,D3D_FEATURE_LEVEL* level,ID3D11DeviceContext** ctx)
{
    const auto hr=originalCreate(adapter,type,software,flags,levels,levelCount,sdk,desc,swap,dev,level,ctx);
    // Observe the game's actual creation after Steam has initialized its chain.
    // A disposable swap chain created early races Steam's own initialization.
    if (SUCCEEDED(hr) && swap && *swap && !originalPresent) {
        auto** table=*reinterpret_cast<void***>(*swap);
        const bool ok=PatchSlot(&table[8],reinterpret_cast<void*>(Present),reinterpret_cast<void**>(&originalPresent));
        host->log("earthworks  real swap-chain Present hook %s; original=%p",ok ? "installed":"failed",reinterpret_cast<void*>(originalPresent));
    }
    return hr;
}
}
bool StartOverlay()
{
    if (host->patchIat(host->engineModule,"d3d11.dll","D3D11CreateDeviceAndSwapChain",reinterpret_cast<void*>(CreateDevice),
        reinterpret_cast<void**>(&originalCreate),"Earthworks graphics creation")) return true;
    host->log("earthworks  graphics creation import hook failed");
    return false;
}
}
