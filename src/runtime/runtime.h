#pragma once
#include "../core/planning.h"
#include "tesmio_api.h"
#include "native_terrain_edit_hook.h"
#include "../core/state_store.h"
#include "../core/blueprints.h"
#include "../core/terrain_section_session.h"
#include "workforce_probe.h"
#include <atomic>
#include <cstdint>

namespace ew {
enum class Action { Pick, Select, NewSite, SetShapeMode, SetGridSnap, SetSiteSafeAngles, FinishSite, CloseSiteEditor, HideSiteDraft, CancelSiteDraft, SetSiteTarget, SetSitePointTarget, AdjustSitePointTarget, SampleSiteTarget, SampleSitePointTarget, SelectSitePoint, SetSitePointSelection, AddSitePoint, RemoveSitePoint, MoveSitePoint, MoveSiteShape, Sample, CancelPick, Target, Clear, Undo, Redo, ConfirmProject, SetDraftSiteName, SelectProject, SelectNamedProject, CreateNamedProject, RenameNamedProject, DeleteNamedProject, RenameSite, AddProjectFacility, RemoveProjectFacility, MoveProjectUp, MoveProjectDown, AssignProject, ClearProjectAssignment, SetSiteVisibility, SetProjectSitesVisibility, StartProject, RestartProject, PauseProject, ResumeProject, ReviewResumeProject, InspectBuilding, ChooseBuilding, ClearInspector, LogInspector, RemoveProject, RefreshFacilities, SettingsChanged, DismissFacilityWarning, RemoveUnresolvedFacilityAssignments, LoadMismatchedSites, DiscardMismatchedSites, SetPrecisionSlope, UndoSiteGeometry, RedoSiteGeometry, SetUniformRamp, SetRectangleDimensions, RotateSiteShape, CaptureBlueprintSite, CaptureBlueprintProject, PlaceBlueprint, SampleBlueprintHeight, BeginBlueprintReference, SurveyTerrainSection, BeginSectionReference, ApplySectionEdit, RotateSiteWheel, RotateBlueprintWheel };
enum class PickMode { DrawSite, Sample, None, InspectBuilding, SampleSitePointTarget, BlueprintReference, SectionReference };
struct Command { Action action; float value = 0; uint64_t generation = 0; uint64_t projectId = 0; unsigned pointIndex = 0; uint32_t sitePointSelectionMask=0; Point point{}; bool allSitePoints=false; char text[MaxSavedNameBytes+1]{}; unsigned slopeTargetIndex=0; bool slopeDegrees=false; double slopeValue=0.0; uint64_t expectedRevision=0, expectedNamedProjectId=0; double rampCrossValue=0.0; std::array<double,MaxSitePoints> rampSideGrades{}; double dimensionsLength=0.0, dimensionsWidth=0.0, rotationDegrees=0.0; std::shared_ptr<const blueprints::Blueprint> blueprint{}; blueprints::Placement blueprintPlacement{}; uint64_t blueprintRequest=0; bool blueprintDirect=false; char blueprintProjectName[MaxSavedNameBytes+1]{}; terrain_section::SurveyRequest sectionRequest{}; terrain_section::Edit sectionEdit{}; bool sectionPointEdit=false; uint64_t sectionPickRequest=0; PickMode expectedPickMode=PickMode::None; };
struct NamedProjectBrief { uint64_t id=0; char name[MaxSavedNameBytes+1]{}; unsigned facilityCount=0; };
struct ProjectFacilityBrief {
    unsigned id=0,eligibleMachines=0;
    unsigned eligibleMachineRateUnits=0;
    float distance=0;
    Point position{};
    bool positionValid=false;
    uint64_t assignedProjectId=0;
    bool machineCountValid=false,machineRateValid=false;
    bool generatedDisplayName=false; // displayName holds the city only in this case.
    char assetName[64]{};
    char displayName[257]{};
    char assignedProjectName[MaxSavedNameBytes+1]{};
};
struct ProjectBrief {
    uint64_t id = 0;
    char name[MaxSavedNameBytes+1]{};
    ProjectStatus status = ProjectStatus::Draft;
    unsigned facilityId = 0;
    unsigned allocatedWorkers = 0, allocatedMachines = 0;
    double allocatedRateUnits = 0;
    float progress = 0;
    bool needsReview = false, visible = true;
    SiteOutline outline{};
    Point a{},b{};
    float target = 0;
};
struct Snapshot {
    bool ready = false, cursorValid = false, cameraValid = false, canUndo = false, canRedo = false;
    bool canUndoSiteGeometry=false, canRedoSiteGeometry=false, canApplyUniformRamp=false;
    bool facilityAssignmentWarning = false;
    bool sharedWriterUncertain = false;
    bool terrainMismatchWarning = false, terrainMismatchDiscardFailed = false;
    bool projectQueued = false;
    bool assignedFacilityFound = false;
    ProjectStatus projectStatus = ProjectStatus::Draft;
    bool projectNeedsReview = false;
    float projectProgress = 0;
    float terrainCellSize = 0;
    float terrainGridOriginX=0,terrainGridOriginZ=0,terrainGridStepX=0,terrainGridStepZ=0;
    bool terrainGridValid=false,lockToGrid=false;
    uint64_t generation = 0, revision = 0;
    uint64_t projectId = 0;
    size_t projectCount = 0, projectTotal = 0;
    size_t namedProjectCount = 0;
    std::array<NamedProjectBrief,MaxSavedProjects> namedProjects{};
    uint64_t selectedNamedProjectId = 0;
    char projectContainerName[MaxSavedNameBytes+1]{};
    char selectedSiteName[MaxSavedNameBytes+1]{};
    char siteDraftName[MaxSavedNameBytes+1] = "Site-1";
    bool siteEditorOpen = false, creatingSite = false;
    SiteShapeMode shapeMode = SiteShapeMode::FreeDraw;
    uint64_t editingSiteId = 0;
    unsigned selectedSitePoint = 0;
    uint32_t selectedSitePointsMask = 1;
    Plan editorPlan{};
    Volumes editorVolumes{};
    bool editorVolumesValid=false;
    unsigned assignedEligibleMachines=0;
    double assignedMachineRateUnits=0;
    unsigned editorAllocatedMachines=0;
    double editorAllocatedRateUnits=0;
    bool assignedMachineReadingsValid=false;
    char siteDraftError[192]{};
    char siteActionError[192]{};
    unsigned assignedFacilityCount = 0, facilityCandidateCount = 0;
    bool facilityListTruncated=false;
    std::array<unsigned,MaxProjectFacilities> assignedFacilityIds{};
    std::array<ProjectFacilityBrief,MaxProjectFacilities> assignedFacilities{};
    std::array<ProjectFacilityBrief,WorldEarthworksFacilities> facilityCandidates{};
    unsigned projectFacilityId = 0;
    float projectFacilityDistance = 0;
    int day = 0, year = 0;
    float time = 0;
    Point cursor{};
    float view[16]{}, projection[16]{};
    Plan plan{};
    Plan queuedPlan{};
    std::array<ProjectBrief,MaxVisibleProjects> projects{};
    Volumes volumes{};
    WorkforceView workforce{};
    PickMode mode = PickMode::None;
    char message[160] = "Load a republic to begin.";
    uint64_t blueprintRequest=0;
    std::shared_ptr<const blueprints::Blueprint> blueprintCapture;
    std::string blueprintMessage;
    std::optional<double> blueprintSampledHeight;
    std::optional<Point> blueprintPickedReference;
    std::shared_ptr<const blueprints::Blueprint> blueprintPreview;
    blueprints::Placement blueprintPreviewPlacement{};
    uint64_t blueprintPreviewRequest=0;
    bool blueprintSuccess=false;
    terrain_section::SurveyRequest sectionResponse{};
    std::shared_ptr<const terrain_section::Survey> sectionSurvey;
    uint64_t sectionPickResponse=0,sectionApplyResponse=0;
    std::optional<Point> sectionPickedReference;
    bool sectionApplySuccess=false;
    std::string sectionMessage;
};
extern const TsmHost* host;
extern std::atomic<bool> panelOpen, mouseCapture, keyboardCapture, leftRelease, mapPickCapture, escapeCapture;
extern std::atomic<uint64_t> tableWheelCaptureUntilMs;
// Suppress native camera axes for a consumed rotation wheel event.
extern std::atomic<uint64_t> rotationWheelCaptureUntilMs;
bool LeftTaken();
bool InstallRuntime();
void ClearInputLatches();
const Snapshot& ReadSnapshot();
bool Enqueue(Command command);
void NotifyNativeTerrainEdit(float x, float z, float brushRadius) noexcept;
bool StartOverlay(); // False if the graphics hook failed.
}
