// SPDX-License-Identifier: GPL-3.0-only
// R6 library: UI owns local files and a detached preview; world changes are
// performed only by the existing runtime command queue.
namespace bp=blueprints;
namespace fs=std::filesystem;
struct BlueprintUiState {
    bp::LibraryCache cache;
    std::shared_ptr<const bp::Blueprint> selected;
    fs::path selectedPath;
    std::string message,placementMessage,duplicateMessage;
    bool messageIsFileSuccess=false;
    bool directDuplicate=false;
    uint64_t duplicateSite=0;
    char name[MaxSavedNameBytes+1]{},projectName[MaxSavedNameBytes+1]{},search[128]{},description[4097]{},exchangePath[4096]{},rename[MaxSavedNameBytes+1]{};
    bp::Placement at{};
    std::optional<float> referenceGround;
    uint64_t generation=~uint64_t{0},sourceProject=0,captureProject=0;
    int filter=0;
    bool saveMode=false,deleteConfirm=false,renameMode=false,newProject=false,fixedPreview=false,placing=false;
    std::optional<bp::FileJob> fileRequest;
    std::shared_ptr<bp::FileMailbox> fileMailbox;
};
BlueprintUiState blueprintUi;
fs::path BlueprintModuleDirectory(HMODULE module){
    std::wstring path(32768,L'\0');
    const DWORD n=GetModuleFileNameW(module,path.data(),static_cast<DWORD>(path.size()));
    if(!n||n>=path.size())return {};
    path.resize(n);return fs::path(path).parent_path();
}
fs::path ResolveBlueprintDataDirectory(){
    std::wstring path(32768,L'\0');
    const DWORD n=GetEnvironmentVariableW(L"LOCALAPPDATA",path.data(),static_cast<DWORD>(path.size()));
    if(!n||n>=path.size())return {};
    path.resize(n);const fs::path base(path);
    return base.is_absolute()?base/"EarthworksPlanning":fs::path{};
}
std::vector<fs::path> LegacyBlueprintPluginDirectories(){
    const auto game=BlueprintModuleDirectory(nullptr);
    std::vector<fs::path> result;
    if(!game.empty()){
        result.push_back(game/"plugins");
        // Standard Steam library layout, also covers switching back to a local DLL.
        if(game.parent_path().filename()==L"common")
            result.push_back(game.parent_path().parent_path()/"workshop"/"content"/"784150"/"3839682596"/"plugins");
    }
    HMODULE module=nullptr;
    if(GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
        reinterpret_cast<LPCWSTR>(&blueprintUi),&module)){
        const auto folder=BlueprintModuleDirectory(module);
        if(!folder.empty())result.push_back(folder);
    }
    return result;
}
void OpenBlueprintLibrary(){blueprintOpen=true;blueprintMinimized=false;focusLibrary=true;}
void CloseBlueprintLibrary(){
    if(blueprintPicking&&!blueprintUi.directDuplicate)Send(Action::CancelPick);
    blueprintOpen=false;
    blueprintRectValid=false;
    keyboardCapture=false;
}
bool QueueFileJob(bp::FileJob job){
    auto& ui=blueprintUi;if(ui.fileMailbox)return false;
    job.generation=ui.generation;job.language=localization::CurrentLanguage();ui.fileMailbox=std::make_shared<bp::FileMailbox>();ui.fileRequest=std::move(job);return true;
}
// Called from Present AFTER Render returned and released guiMutex. The worker
// only sees immutable value data and never calls the game or ImGui.
void DispatchBlueprintFileJob(){
    std::optional<bp::FileJob> request;std::shared_ptr<bp::FileMailbox> mailbox;
    {std::lock_guard<std::recursive_mutex> lock(guiMutex);auto& ui=blueprintUi;if(!ui.fileRequest)return;request=std::move(ui.fileRequest);ui.fileRequest.reset();mailbox=ui.fileMailbox;}
    try{bp::RunFileJob(mailbox,std::move(*request),[](const bp::FileJob& job){
        const auto data=ResolveBlueprintDataDirectory();
        bp::FileResult result{};result.action=job.action;result.generation=job.generation;
        // Existing one-shot file worker; no periodic scan or per-frame I/O.
        static bool prepared=false;
        if(!prepared){
            if(!bp::PrepareLibrary(data,LegacyBlueprintPluginDirectories(),result.message))return result;
            prepared=true;
        }
        if(job.action!=bp::FileAction::OpenFolder)return bp::ExecuteFileJob(data,job);
        const auto root=bp::LibraryRoot(data);std::error_code ec;
        if(!bp::LibraryFolderLocal(data,root)||!fs::is_directory(root,ec)){result.message="Blueprint storage is unavailable.";return result;}
        const HRESULT com=CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED|COINIT_DISABLE_OLE1DDE);
        const auto shell=ShellExecuteW(nullptr,L"open",root.c_str(),nullptr,nullptr,SW_SHOWNORMAL);
        if(SUCCEEDED(com))CoUninitialize();
        result.ok=reinterpret_cast<INT_PTR>(shell)>32;result.message=result.ok?"Blueprint folder opened.":"Could not open Blueprint folder.";return result;
    });}catch(...){mailbox->result.action=request->action;mailbox->result.generation=request->generation;mailbox->result.message="Could not start Blueprint file operation.";mailbox->ready.store(true,std::memory_order_release);}
}
bool QueueBlueprint(Command& c,bool picking=false){
    c.blueprintRequest=++blueprintSerial;
    if(!Enqueue(c)){blueprintUi.placementMessage="Game command queue busy. Try again.";return false;}
    blueprintPending=c.blueprintRequest;blueprintPicking=picking;return true;
}
void SyncBlueprintGeneration(const Snapshot& s){
    auto& ui=blueprintUi;
    if(ui.generation!=s.generation){
        const bool first=ui.generation==~uint64_t{0};ui.generation=s.generation;
        if(!first){blueprintPending=0;blueprintPicking=false;ui.selected.reset();ui.selectedPath.clear();ui.message.clear();ui.messageIsFileSuccess=false;ui.placementMessage.clear();ui.saveMode=false;ui.fixedPreview=false;ui.placing=false;ui.sourceProject=0;ui.directDuplicate=false;ui.duplicateSite=0;ui.duplicateMessage.clear();}
    }
}
void RequestBlueprint(const Snapshot& s,bool project,bool save){
    SyncBlueprintGeneration(s);
    auto& ui=blueprintUi;
    // Saved Sites can go straight to map placement. Drafts retain the existing
    // capture workflow; the runtime requires the draft to be saved or discarded.
    const bool direct=!project&&!save&&!s.creatingSite;
    if(ui.directDuplicate)return;
    if(!direct)OpenBlueprintLibrary();
    auto& message=direct?ui.duplicateMessage:ui.message;
    message.clear();if(!direct)ui.messageIsFileSuccess=false;
    if(ui.fileMailbox){message="Finish the current Blueprint file operation first.";return;}
    if(blueprintPending||s.mode==PickMode::BlueprintReference){message="Finish the current Blueprint placement first.";return;}
    if(direct&&s.mode!=PickMode::None){message="Finish the current Site tool before picking a reference.";return;}
    blueprintSaveCapture=save;ui.captureProject=s.selectedNamedProjectId;
    Command c{};c.action=project?Action::CaptureBlueprintProject:Action::CaptureBlueprintSite;
    c.generation=s.generation;c.projectId=project?s.selectedNamedProjectId:s.editingSiteId;
    if(!project&&s.creatingSite)c.projectId=0;
    if(!QueueBlueprint(c)){message=ui.placementMessage;ui.placementMessage.clear();return;}
    ui.directDuplicate=direct;
    ui.duplicateSite=direct?s.editingSiteId:0;
}
uint64_t BlueprintDestination(const Snapshot& s){
    const auto& ui=blueprintUi;
    return ui.newProject?0:(ui.selectedPath.empty()?ui.sourceProject:s.selectedNamedProjectId);
}
void SuggestBlueprintNames(const Snapshot& s){
    auto& ui=blueprintUi;if(!ui.selected)return;const auto& b=*ui.selected;
    std::vector<std::string> projects,sites;
    for(size_t i=0;i<s.namedProjectCount;++i)projects.emplace_back(s.namedProjects[i].name);
    if(!ui.newProject&&BlueprintDestination(s)==s.selectedNamedProjectId)for(size_t i=0;i<s.projectCount;++i)sites.emplace_back(s.projects[i].name);
    const auto proposed=bp::FreeCopyName(b.name,b.kind==bp::Kind::Project?projects:sites);
    strncpy_s(ui.name,proposed.c_str(),_TRUNCATE);
    const auto project=bp::FreeCopyName(b.name,projects);
    strncpy_s(ui.projectName,project.c_str(),_TRUNCATE);
}
void SelectBlueprint(std::shared_ptr<const bp::Blueprint> value,const fs::path& path,uint64_t source,bool save,const Snapshot& s){
    auto& ui=blueprintUi;ui.selected=std::move(value);ui.selectedPath=path;ui.saveMode=save;
    ui.sourceProject=source;ui.referenceGround.reset();ui.deleteConfirm=false;ui.renameMode=false;ui.fixedPreview=false;ui.placing=false;ui.placementMessage.clear();
    if(!ui.selected)return;
    const auto& b=*ui.selected;ui.newProject=b.kind==bp::Kind::Project||(!source&&!s.selectedNamedProjectId);
    SuggestBlueprintNames(s);if(save)strncpy_s(ui.name,b.name.c_str(),_TRUNCATE);
    strncpy_s(ui.description,b.description.c_str(),_TRUNCATE);
    // Keep the original target height until a map click or an explicit destination sample.
    ui.at={b.reference.x,b.reference.z,0,b.reference.y,!save};
}
// Only dismiss old successful file-operation feedback on an explicit library selection.
void DismissBlueprintFileSuccess(){
    auto& ui=blueprintUi;
    if(ui.messageIsFileSuccess){ui.message.clear();ui.messageIsFileSuccess=false;}
}
void ConsumeBlueprintResults(const Snapshot& s){
    auto& ui=blueprintUi;SyncBlueprintGeneration(s);
    if(ui.fileMailbox&&ui.fileMailbox->ready.load(std::memory_order_acquire)){
        auto result=std::move(ui.fileMailbox->result);ui.fileMailbox.reset();ui.cache.Apply(result);
        // A successful refresh or folder opening is already visible to the player.
        ui.message=result.ok&&(result.action==bp::FileAction::ReadLibrary||result.action==bp::FileAction::OpenFolder)?std::string{}:result.message;
        ui.messageIsFileSuccess=result.ok&&!ui.message.empty();
        if(result.generation==s.generation){
            if(result.added&&(result.action==bp::FileAction::Save||result.action==bp::FileAction::Import||result.action==bp::FileAction::Rename))
                SelectBlueprint(std::make_shared<const bp::Blueprint>(result.added->value),result.added->path,0,false,s);
            else if(result.removeSource&&ui.selectedPath==result.source){ui.selected.reset();ui.selectedPath.clear();ui.fixedPreview=false;}
            else if(result.action==bp::FileAction::ReadLibrary&&result.ok&&!ui.selectedPath.empty()){
                const auto found=std::find_if(ui.cache.entries.begin(),ui.cache.entries.end(),[&](const bp::Entry& e){return e.path==ui.selectedPath&&e.error.empty();});
                if(found==ui.cache.entries.end()){ui.selectedPath.clear();ui.selected.reset();ui.fixedPreview=false;ui.message="Selected Blueprint is no longer available.";ui.messageIsFileSuccess=false;}
                else ui.selected=std::make_shared<const bp::Blueprint>(found->value);
            }
        }
    }
    if(blueprintPending&&s.blueprintRequest==blueprintPending){
        if(ui.directDuplicate){
            // A rejected click keeps the existing cursor tool active for retry.
            if(blueprintPicking&&s.mode==PickMode::BlueprintReference&&!s.blueprintSuccess){ui.duplicateMessage=s.blueprintMessage;return;}
            const bool wasPicking=blueprintPicking;
            blueprintPending=0;blueprintPicking=false;
            if(!wasPicking&&s.blueprintSuccess&&s.blueprintCapture){
                // Do not arm a map tool after the player left the source Site.
                if(s.siteEditorOpen&&!s.creatingSite&&s.editingSiteId==ui.duplicateSite&&s.selectedNamedProjectId==ui.captureProject&&ui.captureProject&&s.mode==PickMode::None){
                    const auto& b=*s.blueprintCapture;
                    std::vector<std::string> names;
                    for(size_t i=0;i<s.projectCount;++i)names.emplace_back(s.projects[i].name);
                    const auto name=bp::FreeCopyName(b.name,names);
                    Command c{};c.action=Action::BeginBlueprintReference;c.generation=s.generation;c.projectId=ui.captureProject;
                    c.blueprint=s.blueprintCapture;c.blueprintDirect=true;
                    c.blueprintPlacement={b.reference.x,b.reference.z,0,b.reference.y,true};
                    strncpy_s(c.text,name.c_str(),_TRUNCATE);
                    if(QueueBlueprint(c,true)){ui.duplicateMessage.clear();return;}
                    ui.duplicateMessage=ui.placementMessage;ui.placementMessage.clear();
                }
            }else if(!s.blueprintSuccess&&std::string_view(s.blueprintMessage)!="Reference pick cancelled."&&std::string_view(s.blueprintMessage)!="Reference pick cancelled by another tool."){
                ui.duplicateMessage=s.blueprintMessage;
            }else ui.duplicateMessage.clear();
            ui.directDuplicate=false;ui.duplicateSite=0;
            return;
        }
        // A failed direct click returns an error but keeps the same map tool.
        if(blueprintPicking&&s.mode==PickMode::BlueprintReference&&!s.blueprintSuccess){ui.placementMessage=s.blueprintMessage;return;}
        blueprintPending=0;blueprintPicking=false;
        if(s.blueprintSuccess&&s.blueprintCapture){SelectBlueprint(s.blueprintCapture,{},ui.captureProject,blueprintSaveCapture,s);ui.message.clear();ui.messageIsFileSuccess=false;}
        else{
            // The new Site, sampled height or selected reference already shows success.
            ui.placementMessage=s.blueprintSuccess?std::string{}:s.blueprintMessage;
            if(!ui.selected||ui.saveMode){ui.message=ui.placementMessage;ui.messageIsFileSuccess=false;ui.placementMessage.clear();}
            if(s.blueprintSuccess&&s.blueprintSampledHeight){ui.at.targetHeight=*s.blueprintSampledHeight;ui.at.relative=true;}
            if(s.blueprintSuccess&&s.blueprintPickedReference&&ui.selected){ui.at=bp::AtReference(*ui.selected,s.blueprintPreviewPlacement,*s.blueprintPickedReference);ui.referenceGround=s.blueprintPickedReference->y;ui.fixedPreview=true;}
            if(ui.placing&&s.blueprintSuccess){ui.fixedPreview=false;SuggestBlueprintNames(s);}
            ui.placing=false;
        }
    }
}
fs::path ExchangePath(const char* raw){
    std::string path=raw;
    const auto first=path.find_first_not_of(" \t\r\n"),last=path.find_last_not_of(" \t\r\n");
    if(first==std::string::npos)return {};
    path=path.substr(first,last-first+1);
    if(path.size()>=2&&path.front()=='"'&&path.back()=='"')path=path.substr(1,path.size()-2);
    return fs::u8path(path);
}
void DrawBlueprintPreview(const bp::Blueprint& b,const bp::Placement& at){
    std::vector<Plan> plans;std::string error;
    if(!bp::Geometry(b,at,plans,error)){ImGui::TextWrapped("%s",localization::Tr(error.c_str()));return;}
    if(ImGui::GetContentRegionAvail().x<240)return;
    if(plans.size()==1){
        const auto& p=plans.front();DrawDimensionsDiagram(p,p,0,false);
        const auto m=precision_dimensions::MeasureRectangle(p);
        if(m.valid&&m.rectangular)ImGui::Text(localization::Tr("%.3f x %.3f m | %.2f m2"),m.length,m.width,p.FootprintArea());
        else ImGui::Text(localization::Tr("%u points | %.2f m2"),static_cast<unsigned>(p.pointCount),p.FootprintArea());
    }else{
        Diagram d(std::clamp(ImGui::GetContentRegionAvail().x*.60f,220.0f,420.0f));
        double minX=plans.front().MinX(),maxX=plans.front().MaxX(),minZ=plans.front().MinZ(),maxZ=plans.front().MaxZ();
        for(const auto& p:plans){minX=std::min(minX,double(p.MinX()));maxX=std::max(maxX,double(p.MaxX()));minZ=std::min(minZ,double(p.MinZ()));maxZ=std::max(maxZ,double(p.MaxZ()));}
        const double scale=std::min((d.size.x-60)/std::max(1.0,maxX-minX),(d.size.y-65)/std::max(1.0,maxZ-minZ));
        auto map=[&](Point p){return ImVec2{static_cast<float>(d.origin.x+d.size.x*.5+(p.x-(minX+maxX)*.5)*scale),static_cast<float>(d.origin.y+d.size.y*.5+10+(p.z-(minZ+maxZ)*.5)*scale)};};
        for(size_t i=0;i<plans.size();++i){const auto& p=plans[i];std::vector<ImVec2> v;for(unsigned j=0;j<p.pointCount;++j)v.push_back(map(p.points[j]));
            DiagramFillPlan(d.draw,p,v,IM_COL32(135,174,136,150));for(unsigned j=0;j<p.pointCount;++j)d.draw->AddLine(v[j],v[(j+1)%p.pointCount],DiagramGreen,1.5f);
            auto c=map(SiteCentroid(p));char label[128]{};sprintf_s(label,localization::Tr("Site %u"),static_cast<unsigned>(i+1));DiagramCentered(d.draw,c.x,c.y,DiagramInk,label);}
        d.draw->AddCircleFilled(map(plans.front().points[0]),6,DiagramAnchor);d.draw->AddText({d.origin.x+10,d.origin.y+8},DiagramInk,localization::Tr("+X right / +Z down"));d.finish();
        ImGui::Text(localization::Tr("%u Sites | shared reference P1"),static_cast<unsigned>(plans.size()));
    }
    ImGui::TextWrapped("%s",localization::Tr("Green: planned footprint | Orange: reference P1. Crown and cut/fill depend on the destination terrain."));
}
void DrawBlueprintMapPreview(const Snapshot& s){
    const auto& ui=blueprintUi;
    const bool visible=(ui.directDuplicate?s.siteEditorOpen:blueprintOpen)&&s.ready&&!s.terrainMismatchWarning&&s.cameraValid;
    if(gameUnderlayInstalled){
        SetFixedBlueprintPreview(s.generation,visible&&blueprintOpen&&!ui.directDuplicate&&s.mode==PickMode::None&&ui.fixedPreview&&!ui.saveMode?ui.selected:nullptr,ui.at);
        return;
    }
    if(!visible)return;
    const bp::Blueprint* value=nullptr;bp::Placement at{};
    if(s.mode==PickMode::BlueprintReference&&s.cursorValid&&s.blueprintPreview){value=s.blueprintPreview.get();at=bp::AtReference(*value,s.blueprintPreviewPlacement,s.cursor);}
    else if(blueprintOpen&&!ui.directDuplicate&&s.mode==PickMode::None&&ui.fixedPreview&&ui.selected&&!ui.saveMode){value=ui.selected.get();at=ui.at;}
    if(!value)return;
    std::vector<Plan> plans;std::string error;
    if(!bp::Geometry(*value,at,plans,error))return;
    for(const auto& plan:plans)DrawQueuedOutline(s,plan,IM_COL32(110,235,180,255));
    ImVec2 marker{};if(Project(s,plans.front().points[0],&marker))ImGui::GetBackgroundDrawList()->AddCircleFilled(marker,6,IM_COL32(255,168,45,255));
}
void DrawBlueprintLibrary(const Snapshot& s,ImVec2 display){
    auto& ui=blueprintUi;
    if(!blueprintOpen||!s.ready){blueprintRectValid=false;return;}
    if(focusLibrary){ImGui::SetNextWindowFocus();focusLibrary=false;}
    if(!ui.directDuplicate&&!ui.fileMailbox&&ui.cache.FirstRead()){bp::FileJob job{};job.action=bp::FileAction::ReadLibrary;QueueFileJob(std::move(job));}
    auto preference=layoutPreferences.blueprints;
    if(preference.x<0)preference.x=static_cast<int>(std::max(12.0f,(display.x-static_cast<float>(preference.w))*.5f));
    const bool collapsed=ui_layout::Collapsed(blueprintMinimized,placementWindowsMinimized);
    const auto w=ui_layout::FitPlacement(preference,display.x,display.y,false,blueprintMinimized,placementWindowsMinimized);
    ImGui::SetNextWindowPos({w.x,w.y},ImGuiCond_Always);ImGui::SetNextWindowSize({w.w,w.h},ImGuiCond_Always);
    ImGui::PushStyleColor(ImGuiCol_WindowBg,{0,0,0,0});ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize,0.0f);
    ImGui::Begin("##EarthworksBlueprintLibrary",nullptr,ImGuiWindowFlags_NoTitleBar|ImGuiWindowFlags_NoResize|ImGuiWindowFlags_NoMove|ImGuiWindowFlags_NoSavedSettings|ImGuiWindowFlags_NoScrollbar|ImGuiWindowFlags_NoScrollWithMouse);
    ImGui::PopStyleVar();ImGui::PopStyleColor();
    const auto pos=ImGui::GetWindowPos(),size=ImGui::GetWindowSize();
    DrawSiteEditorPaper(pos,size,collapsed);
    LayoutGrip("##MoveBlueprints",layoutPreferences.blueprints,w,display,false,false,blueprintMove,size.x-80.0f,false);
    if(!collapsed)LayoutGrip("##ResizeBlueprints",layoutPreferences.blueprints,w,display,false,true,blueprintResize,0.0f,false);
    ImGui::GetWindowDrawList()->AddText({pos.x+10,pos.y+27-ImGui::GetTextLineHeight()*.5f},IM_COL32_WHITE,localization::Tr("Blueprint Library"));
    ImGui::PushStyleColor(ImGuiCol_Text,{1,1,1,1});ImGui::PushStyleColor(ImGuiCol_Button,{0.66f,0.29f,0.25f,1});
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered,{0.76f,0.36f,0.32f,1});ImGui::PushStyleColor(ImGuiCol_ButtonActive,{0.57f,0.22f,0.19f,1});
    ImGui::SetCursorScreenPos({pos.x+size.x-72,pos.y+11});ImGui::BeginDisabled(placementWindowsMinimized);if(ImGui::Button("-##BlueprintMinimize",{26,26}))blueprintMinimized=!blueprintMinimized;ImGui::EndDisabled();
    ImGui::SetCursorScreenPos({pos.x+size.x-38,pos.y+11});if(ImGui::Button("X##BlueprintClose",{26,26}))CloseBlueprintLibrary();ImGui::PopStyleColor(4);
    if(!collapsed&&!blueprintMinimized&&blueprintOpen){
        ImGui::SetCursorScreenPos({pos.x+12,pos.y+56});ImGui::PushStyleColor(ImGuiCol_ChildBg,{0,0,0,0});ImGui::BeginChild("##BlueprintBody",{0,-18});ImGui::PopStyleColor();
        ImGui::PushStyleColor(ImGuiCol_Text,{0.20f,0.145f,0.105f,1.0f});
        ImGui::PushStyleColor(ImGuiCol_Button,{0.77f,0.64f,0.47f,1});ImGui::PushStyleColor(ImGuiCol_ButtonHovered,{0.86f,0.73f,0.55f,1});ImGui::PushStyleColor(ImGuiCol_ButtonActive,{0.70f,0.56f,0.39f,1});
        ImGui::AlignTextToFramePadding();ImGui::TextUnformatted(localization::Tr("Reusable planning files"));ImGui::SameLine();
        GameIconButton("##BlueprintHelp",nullptr,"i##BlueprintHelp",localization::Tr("Blueprint Library\nSaved Site and Project plans can be reused across maps and savegames.\nEach .ewblueprint is a separate file and can be shared with other players.\n\nRefresh Library reads the Sites and Projects folders again.\nSearch and previews use the in-memory library.\nPlacement creates planning only, without starting earthworks."));
        if(blueprintPicking&&!ui.directDuplicate){ImGui::TextWrapped("%s",ui.placing?localization::Tr("Left-click the terrain to create the planning."):localization::Tr("Click the terrain to set P1. The green outline follows the cursor."));
            if(ImGui::Button(localization::Label("Cancel map placement").c_str()))Send(Action::CancelPick);
            if(!ui.placementMessage.empty())ImGui::TextWrapped("%s",localization::TrMessage(ui.placementMessage).c_str());}
        if(ui.fileMailbox)ImGui::TextUnformatted(localization::Tr("Blueprint file operation in progress..."));
        if(!ui.message.empty())ImGui::TextWrapped("%s",localization::TrMessage(ui.message).c_str());
        ImGui::BeginDisabled(blueprintPending!=0||ui.fileMailbox!=nullptr);
        if(ImGui::Button(localization::Label("Refresh Library").c_str())){bp::FileJob job{};job.action=bp::FileAction::ReadLibrary;QueueFileJob(std::move(job));}
        SameLineIfFits(LocalizedButtonWidth("Open Blueprint Folder"));if(ImGui::Button(localization::Label("Open Blueprint Folder").c_str())){bp::FileJob job{};job.action=bp::FileAction::OpenFolder;QueueFileJob(std::move(job));}
        const auto filterRow=EqualModeButtons({"All","Sites","Projects"});
        if(SelectedModeButton(localization::Label("All").c_str(),ui.filter==0,filterRow.Size()))ui.filter=0;
        filterRow.Next(1);if(SelectedModeButton(localization::Label("Sites").c_str(),ui.filter==1,filterRow.Size()))ui.filter=1;
        filterRow.Next(2);if(SelectedModeButton(localization::Label("Projects").c_str(),ui.filter==2,filterRow.Size()))ui.filter=2;
        ImGui::SetNextItemWidth(-1);ImGui::InputTextWithHint("##BlueprintSearch",localization::Tr("Search blueprints..."),ui.search,sizeof(ui.search));nameTextEditing|=ImGui::IsItemActive();
        if(ImGui::BeginChild("##BlueprintList",{0,150},ImGuiChildFlags_Borders)){
            for(size_t i=0;i<ui.cache.entries.size();++i){const auto& e=ui.cache.entries[i];const auto file=e.path.filename().u8string();
                const bool project=e.error.empty()?e.value.kind==bp::Kind::Project:e.path.parent_path().filename()==L"Projects";
                if((ui.filter==1&&project)||(ui.filter==2&&!project))continue;
                if(ui.search[0]&&e.value.name.find(ui.search)==std::string::npos&&file.find(ui.search)==std::string::npos)continue;
                ImGui::PushID(static_cast<int>(i));
                if(!e.error.empty())ImGui::TextWrapped("%s: %s",file.c_str(),localization::Tr(e.error.c_str()));
                else {const auto occurrence=e.displayOrdinal;const auto label=e.value.name+(project?localization::Tr(" [Project]"):localization::Tr(" [Site]"))+(occurrence>1?" ("+std::to_string(occurrence)+")":"")+"###"+file;if(ImGui::Selectable(label.c_str(),ui.selectedPath==e.path)){DismissBlueprintFileSuccess();SelectBlueprint(std::make_shared<const bp::Blueprint>(e.value),e.path,0,false,s);}}
                ImGui::PopID();
            }
        }ImGui::EndChild();
        if(ui.selected){
            const auto& b=*ui.selected;const bool project=b.kind==bp::Kind::Project;
            ImGui::Separator();ImGui::TextWrapped("%s: %s",project?localization::Tr("Project"):localization::Tr("Site"),b.name.c_str());
            if(ui.selectedPath.empty()&&!ui.saveMode)ImGui::TextWrapped("%s",project?localization::Tr("Duplicate Project"):localization::Tr("Duplicate Site"));
            if(!ui.selectedPath.empty()){
                if(ImGui::Button(localization::Label("Duplicate Blueprint").c_str())){ui.saveMode=true;ui.selectedPath.clear();ui.renameMode=false;ui.deleteConfirm=false;ui.fixedPreview=false;const auto proposed=bp::FreeCopyName(b.name,{});strncpy_s(ui.name,proposed.c_str(),_TRUNCATE);}
                SameLineIfFits(LocalizedButtonWidth("Rename Blueprint"));if(ImGui::Button(localization::Label("Rename Blueprint").c_str())){ui.renameMode=true;ui.deleteConfirm=false;strncpy_s(ui.rename,b.name.c_str(),_TRUNCATE);}
                SameLineIfFits(LocalizedButtonWidth("Delete Blueprint"));if(ImGui::Button(localization::Label("Delete Blueprint").c_str())){ui.deleteConfirm=true;ui.renameMode=false;}
                if(ui.renameMode){ImGui::InputText(localization::Label("New Blueprint name").c_str(),ui.rename,sizeof(ui.rename));nameTextEditing|=ImGui::IsItemActive();
                    if(ImGui::Button(localization::Label("Apply Rename").c_str())){if(b.name==ui.rename){ui.renameMode=false;ui.message.clear();ui.messageIsFileSuccess=false;}else{bp::FileJob job{};job.action=bp::FileAction::Rename;job.source=ui.selectedPath;job.value=b;job.value.name=ui.rename;QueueFileJob(std::move(job));}}
                    SameLineIfFits(LocalizedButtonWidth("Cancel Rename"));if(ImGui::Button(localization::Label("Cancel Rename").c_str()))ui.renameMode=false;}
                if(ui.deleteConfirm){ImGui::TextWrapped(localization::Tr("Delete %s? Existing plans are not affected."),b.name.c_str());if(ImGui::Button(localization::Label("Confirm Delete").c_str())){bp::FileJob job{};job.action=bp::FileAction::Delete;job.source=ui.selectedPath;job.value=b;QueueFileJob(std::move(job));ui.deleteConfirm=false;}
                    SameLineIfFits(LocalizedButtonWidth("Keep Blueprint"));if(ImGui::Button(localization::Label("Keep Blueprint").c_str()))ui.deleteConfirm=false;}
            }
            // The preview stays next to the library list, independent of placement controls.
            const bool previewOpen=ImGui::TreeNodeEx(localization::Label("Blueprint Preview").c_str(),ImGuiTreeNodeFlags_NoTreePushOnOpen);
            ImGui::SameLine();GameIconButton("##BlueprintPreviewHelp",nullptr,"i##BlueprintPreviewHelp",localization::Tr("The preview shows actual planned footprints at a shared scale.\nOrange: common P1 reference.\nCrown, slopes and volumes are recalculated from destination terrain.\nThis preview is not a terrain survey."));
            if(previewOpen)DrawBlueprintPreview(b,ui.at);
            ImGui::Separator();
            if(ui.saveMode){
                ImGui::InputText(localization::Label("Blueprint name").c_str(),ui.name,sizeof(ui.name));nameTextEditing|=ImGui::IsItemActive();
                ImGui::InputTextMultiline(localization::Label("Description").c_str(),ui.description,sizeof(ui.description),{0,60});nameTextEditing|=ImGui::IsItemActive();
                if(ImGui::Button(localization::Label("Save Blueprint").c_str())){bp::FileJob job{};job.action=bp::FileAction::Save;job.value=b;job.value.name=ui.name;job.value.description=ui.description;QueueFileJob(std::move(job));}
            }else{
                ImGui::TextUnformatted(localization::Tr("Target Project"));ImGui::SameLine();GameIconButton("##TargetProjectHelp",nullptr,"i##TargetProjectHelp",localization::Tr("Same Project: add the copy to the original Project.\nCurrent Project: add the saved Blueprint to the currently selected Project.\nExisting Sites remain unchanged.\n\nNew Project: create a separate Project for the copied planning."));
                const char* existingProjectKey=ui.selectedPath.empty()?"Same Project":"Current Project";
                const auto projectRow=EqualModeButtons({existingProjectKey,"New Project"});
                if(SelectedModeButton(localization::Label(existingProjectKey).c_str(),!ui.newProject,projectRow.Size())){ui.newProject=false;SuggestBlueprintNames(s);}
                projectRow.Next(1);if(SelectedModeButton(localization::Label("New Project").c_str(),ui.newProject,projectRow.Size())){ui.newProject=true;SuggestBlueprintNames(s);}
                const auto destination=BlueprintDestination(s);
                if(ui.newProject){ImGui::InputText(localization::Label("New Project name").c_str(),project?ui.name:ui.projectName,sizeof(ui.name));nameTextEditing|=ImGui::IsItemActive();}
                else{const char* targetName=localization::Tr("Select a Project");for(size_t i=0;i<s.namedProjectCount;++i)if(s.namedProjects[i].id==destination)targetName=s.namedProjects[i].name;ImGui::TextWrapped(localization::Tr("Destination: %s"),targetName);}
                if(!project){ImGui::InputText(localization::Label("New Site name").c_str(),ui.name,sizeof(ui.name));nameTextEditing|=ImGui::IsItemActive();}
                const bool liveAngle=blueprintPicking&&s.mode==PickMode::BlueprintReference&&s.blueprintPreviewRequest==blueprintPending;
                double previewAngle=s.blueprintPreviewPlacement.rotationDegrees;
                ImGui::BeginDisabled(liveAngle);
                PrecisionStepRow("BlueprintRotation",localization::Tr("Rotation change (degrees)"),liveAngle?&previewAngle:&ui.at.rotationDegrees,1.0,171.0f,"%.3f");
                ImGui::EndDisabled();
                ImGui::Separator();
                ImGui::TextUnformatted(localization::Tr("Height placement mode"));
                if(ImGui::RadioButton(localization::Label("Relative Heights").c_str(),ui.at.relative)){
                    if(!ui.at.relative&&ui.referenceGround)ui.at.targetHeight=double(*ui.referenceGround)+b.referenceHeightOffset.value_or(0.0);
                    ui.at.relative=true;
                }
                SameLineIfFits(ImGui::GetFrameHeight()+ImGui::GetStyle().ItemInnerSpacing.x+ImGui::CalcTextSize(localization::Tr("Absolute Heights")).x);
                if(ImGui::RadioButton(localization::Label("Absolute Heights").c_str(),!ui.at.relative))ui.at.relative=false;
                if(ui.at.relative){ImGui::TextWrapped("%s",localization::Tr("Map clicks sample ground at P1 and preserve the original reference height offset. For exact coordinates, enter the target height or sample the destination."));}
                else ImGui::Text(localization::Tr("Original reference height: %.3f m"),static_cast<double>(b.reference.y));
                ImGui::Separator();
                auto placementCommand=[&](Action action,bool direct){Command c{};c.action=action;c.generation=s.generation;c.projectId=destination;c.blueprint=ui.selected;c.blueprintPlacement=ui.at;c.blueprintDirect=direct;
                    strncpy_s(c.text,ui.name,_TRUNCATE);strncpy_s(c.blueprintProjectName,ui.projectName,_TRUNCATE);return c;};
                const bool unavailable=s.creatingSite||s.mode!=PickMode::None||(!ui.newProject&&!destination);
                ImGui::BeginDisabled(unavailable);
                if(ImGui::Button(localization::Label("Place on map").c_str())){auto c=placementCommand(Action::BeginBlueprintReference,true);if(QueueBlueprint(c,true)){ui.placing=true;ui.fixedPreview=false;ui.placementMessage.clear();}}
                ImGui::SameLine();GameIconButton("##DirectPlacementHelp",nullptr,"i##DirectPlacementHelp",localization::Tr("blueprint.direct.placement.help"));
                ImGui::EndDisabled();
                const bool precise=ImGui::TreeNodeEx(localization::Label("Precise placement").c_str(),ImGuiTreeNodeFlags_NoTreePushOnOpen);ImGui::SameLine();GameIconButton("##PrecisePlacementHelp",nullptr,"i##PrecisePlacementHelp",localization::Tr("blueprint.precise.placement.help"));
                if(precise){
                    ImGui::BeginDisabled(unavailable);
                    if(ImGui::Button(localization::Label("Pick reference on map").c_str())){auto c=placementCommand(Action::BeginBlueprintReference,false);if(QueueBlueprint(c,true)){ui.placing=false;ui.fixedPreview=false;ui.placementMessage.clear();}}
                    ImGui::EndDisabled();
                    // Reserve space for the longest visible translated reference label.
                    // Keep the three fields aligned; stack wrapped labels at narrow widths.
                    const float widestReferenceLabel=std::max({ImGui::CalcTextSize(localization::Tr("Reference X (m)")).x,
                        ImGui::CalcTextSize(localization::Tr("Reference Z (m)")).x,
                        ui.at.relative?ImGui::CalcTextSize(localization::Tr("Reference target height (m)")).x:0.0f});
                    const auto referenceLayout=ui_style_metrics::LabeledInputLayout(ImGui::GetContentRegionAvail().x,
                        ImGui::CalcItemWidth(),widestReferenceLabel,ImGui::GetStyle().ItemInnerSpacing.x,116.0f);
                    auto referenceInput=[&](const char* key,double* value){
                        std::string inputLabel=localization::Label(key);
                        if(referenceLayout.stacked){ImGui::TextWrapped("%s",localization::Tr(key));inputLabel=std::string("###")+key;}
                        ImGui::SetNextItemWidth(referenceLayout.width);
                        const bool changed=ImGui::InputDouble(inputLabel.c_str(),value,0,0,"%.3f");
                        nameTextEditing|=ImGui::IsItemActive();return changed;
                    };
                    if(referenceInput("Reference X (m)",&ui.at.x)){ui.fixedPreview=true;ui.referenceGround.reset();}
                    if(referenceInput("Reference Z (m)",&ui.at.z)){ui.fixedPreview=true;ui.referenceGround.reset();}
                    if(ui.at.relative)referenceInput("Reference target height (m)",&ui.at.targetHeight);
                    ImGui::BeginDisabled(unavailable);
                    if(ui.at.relative&&ImGui::Button(localization::Label("Sample destination reference").c_str())){auto c=placementCommand(Action::SampleBlueprintHeight,false);QueueBlueprint(c);}
                    const char* label=ui.selectedPath.empty()?(project?"Create Project Copy":"Create Site Copy"):(project?"Place Project Blueprint":"Place Site Blueprint");
                    if(ImGui::Button(localization::Label(label).c_str())){auto c=placementCommand(Action::PlaceBlueprint,false);if(QueueBlueprint(c)){ui.placing=true;ui.placementMessage.clear();}}
                    ImGui::EndDisabled();
                }
                if(!blueprintPicking&&!ui.placementMessage.empty())ImGui::TextWrapped("%s",localization::TrMessage(ui.placementMessage).c_str());
                if(s.creatingSite)ImGui::TextWrapped("%s",localization::Tr("Save or discard the open Site draft before placing a copy."));
            }
        }
        if(ImGui::CollapsingHeader(localization::Label("Import / Export").c_str())){
            ImGui::TextWrapped("%s",localization::Tr("Enter a Blueprint file path to import, or an existing folder path to export. You can also exchange files directly using Open Blueprint Folder."));
            ImGui::InputTextWithHint("##ExchangePath",localization::Tr("File or folder path..."),ui.exchangePath,sizeof(ui.exchangePath));nameTextEditing|=ImGui::IsItemActive();
            ImGui::BeginDisabled(!ui.exchangePath[0]);
            if(ImGui::Button(localization::Label("Import Blueprint").c_str())){bp::FileJob job{};job.action=bp::FileAction::Import;job.source=ExchangePath(ui.exchangePath);QueueFileJob(std::move(job));}
            SameLineIfFits(LocalizedButtonWidth("Export Blueprint"));ImGui::BeginDisabled(ui.selectedPath.empty()||!ui.selected);
            if(ImGui::Button(localization::Label("Export Blueprint").c_str())&&ui.selected){bp::FileJob job{};job.action=bp::FileAction::Export;job.destination=ExchangePath(ui.exchangePath);job.value=*ui.selected;QueueFileJob(std::move(job));}
            ImGui::EndDisabled();ImGui::EndDisabled();
        }
        ImGui::EndDisabled();
        if(blueprintPending&&!blueprintPicking)ImGui::TextUnformatted(localization::Tr("Pending game command..."));
        ImGui::PopStyleColor(4);ImGui::EndChild();
    }
    RememberRect(&blueprintRect);blueprintRectValid=blueprintOpen;ImGui::End();
}

