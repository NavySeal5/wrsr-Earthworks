// SPDX-License-Identifier: GPL-3.0-only
// Included by overlay.cpp after the original window and drawing helpers.
namespace ts=terrain_section;
namespace sd=section_diagram;
struct SectionUi {
    ts::Session cache;
    bool active=false,pointEdit=false,showOther=true,dirty=true,changed=false;
    uint64_t generation=0,project=0,site=0,revision=0,serial=0,pickPending=0,applyPending=0;
    int pickEnd=0,mode=0,exaggeration=0,point=1,dragHandle=-1;
    float fraction=50.0f;
    std::optional<Point> first,last;
    std::optional<ts::Line> line;
    ts::Edit edit{};
    double pointHeight=0,dragA=0,dragB=0,dragPoint=0,nextSurveyTime=0;
    bool dragBoth=false;
    sd::Drag drag;sd::PointGrip pointGrip{};bool pointGripReady=false;
    std::optional<site_edit_history::Geometry> displayedGeometry;
    std::shared_ptr<const ts::Survey> displayedSurvey;
    float displayedBlend=0;
    ts::Profile profile;
    Plan candidate{};
    custom_slopes::Status error=custom_slopes::Status::Ok;
    std::string status;
} sectionUi;
Command SectionCommand(const Snapshot& s,Action action){
    Command c{};c.action=action;c.generation=s.generation;c.projectId=s.creatingSite?0:s.editingSiteId;
    c.expectedNamedProjectId=s.selectedNamedProjectId;c.expectedRevision=s.revision;return c;
}
void ResetSectionEdit(SectionUi& u,const Plan& plan){
    u.drag.End();u.dragHandle=-1;u.pointGripReady=false;u.edit={};u.changed=false;u.dirty=true;
    u.point=std::clamp(u.point,1,static_cast<int>(plan.pointCount));u.pointHeight=plan.points[static_cast<unsigned>(u.point-1)].y;
}
void CloseSection(const Snapshot& s){
    auto& u=sectionUi;if(u.active&&u.generation==s.generation&&(s.mode==PickMode::SectionReference||(u.pickPending&&s.mode==PickMode::None)))Send(Action::CancelPick);
    u.cache.Close();u.nextSurveyTime=0;u.active=false;u.line.reset();u.first.reset();u.last.reset();u.pickPending=u.applyPending=0;u.drag.End();u.dragHandle=-1;u.displayedSurvey=nullptr;u.displayedGeometry.reset();u.profile={};u.changed=false;u.dirty=true;
    sectionRectValid=false;
}
ImVec2 SectionXY(sd::XY p){return {static_cast<float>(p.x),static_cast<float>(p.y)};}
void SectionHelp(const char* id,const char* text){const float n=InfoIconDiameter();ImGui::SameLine();const std::string fallback=std::string("i")+id;GameIconButton(id,nullptr,fallback.c_str(),text,{n,n});}
void DrawSectionMap(const Snapshot& s){
    auto& u=sectionUi;
    if(!panelOpen||!sectionOpen||!s.siteEditorOpen||!s.ready||u.generation!=s.generation||u.project!=s.selectedNamedProjectId||u.site!=(s.creatingSite?0:s.editingSiteId))return;
    const ImU32 color=u.mode==0?IM_COL32(75,160,245,255):u.mode==1?IM_COL32(185,125,235,255):IM_COL32(248,168,60,255);
    auto* draw=ImGui::GetBackgroundDrawList();
    auto line=[&](Point a,Point b){ImVec2 x{},y{};a.y+=0.12f;b.y+=0.12f;if(Project(s,a,&x)&&Project(s,b,&y))draw->AddLine(x,y,color,2.5f);};
    auto marker=[&](Point p,const char* label){ImVec2 x{};p.y+=.2f;if(Project(s,p,&x)){draw->AddCircleFilled(x,4,color);draw->AddText({x.x+6,x.y-10},color,label);}};
    if(s.mode==PickMode::SectionReference&&s.cursorValid){
        marker(s.cursor,u.pickEnd==0?"A":"B");if(u.pickEnd==1&&u.first){line(*u.first,s.cursor);marker(*u.first,"A");}return;
    }
    if(const auto& survey=u.cache.Data();survey&&u.line){
        const bool approximate=!ts::SameLine(survey->line,*u.line);
        std::optional<Point> prev,first,last;
        for(const auto& g:survey->points){if(!g.height){prev.reset();continue;}const auto q=ts::At(*u.line,g.t);Point p{static_cast<float>(q.x),*g.height,static_cast<float>(q.z)};
            if(prev)line(*prev,p);if(!first)first=p;last=p;prev=p;}
        if(first)marker(*first,approximate?"A ~":"A");if(last)marker(*last,approximate?"B ~":"B");
    }else if(u.mode==2){if(u.first)marker(*u.first,"A");if(u.last)marker(*u.last,"B");}
}
void SectionTopView(const Plan& plan,const std::optional<ts::Line>& line,int mode,int selected){
    const ImVec2 origin=ImGui::GetCursorScreenPos();const float width=std::max(40.0f,ImGui::GetContentRegionAvail().x),height=std::clamp(width*.36f,190.0f,310.0f);
    ImGui::Dummy({width,height});auto* d=ImGui::GetWindowDrawList();d->AddRectFilled(origin,{origin.x+width,origin.y+height},IM_COL32(250,239,216,255));
    double loX=plan.MinX(),hiX=plan.MaxX(),loZ=plan.MinZ(),hiZ=plan.MaxZ();
    if(line){loX=std::min({loX,line->start.x,line->end.x});hiX=std::max({hiX,line->start.x,line->end.x});loZ=std::min({loZ,line->start.z,line->end.z});hiZ=std::max({hiZ,line->start.z,line->end.z});}
    const double scale=std::min(std::max(1.0,width-64.0)/std::max(1.0,hiX-loX),(height-48.0)/std::max(1.0,hiZ-loZ));
    auto map=[&](ts::V p){return ImVec2{origin.x+width*.5f+static_cast<float>((p.x-(loX+hiX)*.5)*scale),origin.y+height*.5f+static_cast<float>((p.z-(loZ+hiZ)*.5)*scale)};};
    std::vector<ImVec2> footprint;footprint.reserve(plan.pointCount);for(unsigned i=0;i<plan.pointCount;++i)footprint.push_back(map(ts::XZ(plan.points[i])));
    DiagramFillPlan(d,plan,footprint,IM_COL32(100,141,100,55));
    const ImU32 green=IM_COL32(83,122,82,255),accent=IM_COL32(208,131,32,255);
    for(unsigned i=0;i<plan.pointCount;++i){const auto a=map(ts::XZ(plan.points[i])),b=map(ts::XZ(plan.points[(i+1)%plan.pointCount]));d->AddLine(a,b,green,1.6f);d->AddCircleFilled(a,3.0f,green);}
    std::vector<sd::LabelBox> labels;const sd::LabelBox area{origin.x+3,origin.y+3,width-6,height-6};
    auto annotate=[&](ImVec2 a,const char* text,ImU32 c,bool below){const auto sz=ImGui::CalcTextSize(text);if(const auto place=sd::PlaceLabel({a.x,a.y},sz.x,sz.y,area,labels,below))d->AddText({static_cast<float>(place->x),static_cast<float>(place->y)},c,text);};
    for(unsigned i=0;i<plan.pointCount;++i){const auto at=map(ts::XZ(plan.points[i]));labels.push_back({at.x-4,at.y-4,8,8});}
    if(line){const auto a=map(line->start),b=map(line->end);const ImU32 color=mode==0?IM_COL32(54,126,200,255):mode==1?IM_COL32(146,97,197,255):IM_COL32(187,128,47,255);d->AddLine(a,b,color,2.0f);d->AddCircleFilled(a,4,color);d->AddCircleFilled(b,4,color);labels.push_back({a.x-4,a.y-4,8,8});labels.push_back({b.x-4,b.y-4,8,8});annotate(a,"A",color,false);annotate(b,"B",color,false);}
    if(selected>0&&selected<=static_cast<int>(plan.pointCount)){const auto at=map(ts::XZ(plan.points[static_cast<unsigned>(selected-1)]));d->AddCircle(at,8.0f,accent,0,2.0f);char label[16]{};sprintf_s(label,"P%d",selected);annotate(at,label,accent,true);}
    if(plan.pointCount<=8)for(unsigned i=0;i<plan.pointCount;++i){if(selected==static_cast<int>(i+1))continue;char label[16]{};sprintf_s(label,"P%u",i+1);annotate(map(ts::XZ(plan.points[i])),label,green,true);}
    d->AddRect(origin,{origin.x+width,origin.y+height},IM_COL32(180,157,122,255));
}
void SectionLegend(const char* text,ImU32 color){ImGui::PushStyleColor(ImGuiCol_Text,ImGui::ColorConvertU32ToFloat4(color));ImGui::TextWrapped("%s",text);ImGui::PopStyleColor();}
void UpdateSectionProfile(SectionUi& u,const Plan& base,const Plan& displayed,float blend,bool other){
    const auto& survey=u.cache.Data();if(!survey)return;
    const auto geometry=site_edit_history::Capture(displayed,0,0);
    if(!u.dirty&&u.displayedSurvey==survey&&u.displayedBlend==blend&&u.displayedGeometry&&site_edit_history::Same(*u.displayedGeometry,geometry))return;
    u.dirty=false;u.displayedSurvey=survey;u.displayedGeometry=geometry;u.displayedBlend=blend;
    u.candidate=displayed;u.error=custom_slopes::Status::Ok;
    if(!other&&u.changed){u.error=u.pointEdit?ts::AdjustPoint(base,static_cast<unsigned>(u.point-1),u.pointHeight,&u.candidate):ts::Adjust(base,survey->line,u.edit,&u.candidate);}
    u.profile=ts::Evaluate(u.candidate,*survey,blend);
    if(!u.changed){
        const auto first=std::find_if(u.profile.points.begin(),u.profile.points.end(),[](const auto& v){return v.control.has_value();});
        const auto last=std::find_if(u.profile.points.rbegin(),u.profile.points.rend(),[](const auto& v){return v.control.has_value();});
        if(first!=u.profile.points.end()&&last!=u.profile.points.rend()){u.edit.stationA=first->distance;u.edit.stationB=last->distance;}else u.edit={};
    }
}
sd::Frame SectionChartFrame(const ts::Profile& profile,double length,ImVec2 origin,float width,float height,int exaggeration){
    const float topMargin=ImGui::GetTextLineHeight()*2.0f+10.0f;
    const auto axis=ts::HeightAxis(profile);char low[48]{},high[48]{};
    const int decimals=std::clamp(static_cast<int>(std::ceil(-std::log10(axis.step))),0,6);
    sprintf_s(low,"%.*f",decimals,axis.lo);sprintf_s(high,"%.*f",decimals,axis.hi);
    const float leftMargin=std::max(80.0f,std::max(ImGui::CalcTextSize(low).x,ImGui::CalcTextSize(high).x)+14.0f);
    return sd::FitScaled(profile,length,origin.x+leftMargin,origin.y+topMargin,std::max(1.0f,width-leftMargin-18.0f),height-topMargin-44.0f,static_cast<double>(exaggeration));
}
void DrawSectionProfile(SectionUi& u,const Snapshot& s,bool canEdit,float requestedHeight){
    const auto& survey=u.displayedSurvey;if(!survey||u.profile.points.empty())return;
    const double length=ts::Length(survey->line);const ImVec2 origin=ImGui::GetCursorScreenPos();
    const float width=std::max(100.0f,ImGui::GetContentRegionAvail().x),height=std::max(210.0f,requestedHeight);
    ImGui::InvisibleButton("##SectionGraph",{width,height});const bool hovered=ImGui::IsItemHovered();const auto mouse=ImGui::GetIO().MousePos;
    if(u.pointEdit&&canEdit&&!u.pointGripReady){u.pointGrip=sd::SelectPointGrip(s.editorPlan,*survey,u.profile,static_cast<unsigned>(u.point-1),s.terrainCellSize);u.pointGripReady=true;}
    if(u.drag.active){
        if((ImGui::IsItemActive()||ImGui::IsItemDeactivated())&&canEdit){
            if(ImGui::IsItemActive()){const auto vp=ImGui::GetWindowPos(),vs=ImGui::GetWindowSize();u.drag.Advance(mouse.y,ImGui::GetIO().DeltaTime,vp.y+4.0f,vp.y+vs.y-4.0f);}
            const double delta=u.drag.Delta(mouse.y);const double a=u.dragA+((u.dragHandle==0||u.dragBoth)?delta:0),b=u.dragB+((u.dragHandle==1||u.dragBoth)?delta:0),h=u.dragPoint+delta/(u.pointEdit&&u.pointGrip.response>=.1?u.pointGrip.response:1.0);
            if(u.pointEdit?h!=u.pointHeight:a!=u.edit.deltaA||b!=u.edit.deltaB){if(u.pointEdit)u.pointHeight=h;else{u.edit.deltaA=a;u.edit.deltaB=b;}u.changed=true;u.dirty=true;UpdateSectionProfile(u,s.editorPlan,s.editorPlan,s.terrainCellSize,false);}
        }
        if(!ImGui::IsItemActive()||!canEdit){u.drag.End();u.dragHandle=-1;}
    }
    const float topMargin=ImGui::GetTextLineHeight()*2.0f+10.0f;
    sd::Frame frame=SectionChartFrame(u.profile,length,origin,width,height,u.exaggeration);
    const auto* proxy=u.pointEdit&&canEdit&&u.pointGrip.valid?sd::PlannedGrip(u.profile,u.pointGrip.station):nullptr;
    if(u.drag.active){
        frame=u.drag.frozen;
        const auto* selected=u.pointEdit?proxy:sd::Nearest(u.profile,u.dragHandle==0?u.edit.stationA:u.edit.stationB);
        const auto heightValue=selected?(u.pointEdit?selected->target:selected->control):std::optional<float>{};
        if(heightValue&&u.error==custom_slopes::Status::Ok&&(!u.pointEdit||u.pointGrip.response>=.1))frame=sd::FollowDrag(frame,u.profile,*heightValue,mouse.y-u.drag.grabOffset);
    }
    if(!frame.Valid())return;
    auto* d=ImGui::GetWindowDrawList();d->AddRectFilled(origin,{origin.x+width,origin.y+height},IM_COL32(250,241,222,255));
    const ImU32 ink=IM_COL32(83,65,46,255),grid=IM_COL32(179,157,127,80),ground=IM_COL32(137,101,63,255),plannedColor=IM_COL32(43,119,178,255),control=IM_COL32(100,138,88,255);
    const ImVec2 tl{static_cast<float>(frame.left),static_cast<float>(frame.top)},br{static_cast<float>(frame.left+frame.width),static_cast<float>(frame.top+frame.height)};
    d->AddText({origin.x+5,origin.y+3},ink,localization::Tr("section.axis.height"));
    // Draw grid and skip labels that would overlap at small or true-scale sizes.
    float prevY=-10000.0f;
    for(double h=std::floor(frame.heights.hi/frame.heights.step)*frame.heights.step;h>=frame.heights.lo;h-=frame.heights.step){
        const float y=static_cast<float>(frame.Map(0,h).y);d->AddLine({tl.x,y},{br.x,y},grid);
        if(y-prevY>=ImGui::GetTextLineHeight()+3){char text[48]{};sprintf_s(text,"%.*f",std::clamp(static_cast<int>(std::ceil(-std::log10(frame.heights.step))),0,6),std::abs(h)<frame.heights.step*1e-6?0.0:h);const auto size=ImGui::CalcTextSize(text);d->AddText({tl.x-size.x-6,y-size.y*.5f},ink,text);prevY=y;}
    }
    const auto ticks=sd::DistanceTicks(length,static_cast<unsigned>(std::max(2.0,frame.width/80.0)));
    float prevRight=-10000;for(size_t i=0;i<ticks.size();++i){const float x=static_cast<float>(frame.Map(ticks[i],0).x);d->AddLine({x,tl.y},{x,br.y},grid);char text[48]{};sprintf_s(text,length<10?"%.2f":length<100?"%.1f":"%.0f",ticks[i]);const auto size=ImGui::CalcTextSize(text);const float left=i==0?x:i+1==ticks.size()?x-size.x:x-size.x*.5f;
        if(left>prevRight+4&&(i+1==ticks.size()||left+size.x<br.x-48)){d->AddText({left,br.y+5},ink,text);prevRight=left+size.x;}}
    const char* distanceLabel=localization::Tr("Distance (m)");d->AddText({origin.x+(width-ImGui::CalcTextSize(distanceLabel).x)*.5f,origin.y+height-ImGui::GetTextLineHeight()-3},ink,distanceLabel);
    d->PushClipRect(tl,br,true);
    for(const auto& band:sd::Bands(u.profile,frame)){ImVec2 corners[4]{};for(size_t i=0;i<4;++i)corners[i]=SectionXY(band.corners[band.fill?3-i:i]);d->AddConvexPolyFilled(corners,4,band.fill?IM_COL32(91,163,121,90):IM_COL32(195,83,67,90));}
    std::vector<sd::Segment> profileLines;
    for(size_t i=1;i<u.profile.points.size();++i){const auto& a=u.profile.points[i-1];const auto& b=u.profile.points[i];
        if(a.ground&&b.ground){const auto p0=frame.Map(a.distance,*a.ground),p1=frame.Map(b.distance,*b.ground);d->AddLine(SectionXY(p0),SectionXY(p1),ground,2.0f);profileLines.push_back({p0,p1});}
        if(u.profile.plannedSegments[i-1]&&a.target&&b.target){const auto p0=frame.Map(a.distance,*a.target),p1=frame.Map(b.distance,*b.target);d->AddLine(SectionXY(p0),SectionXY(p1),plannedColor,2.3f);profileLines.push_back({p0,p1});}
        if(canEdit&&!u.pointEdit&&u.profile.plannedSegments[i-1]&&a.control&&b.control){const auto p0=frame.Map(a.distance,*a.control),p1=frame.Map(b.distance,*b.control);d->AddLine(SectionXY(p0),SectionXY(p1),control,1.3f);profileLines.push_back({p0,p1});}
    }
    ImVec2 handles[2]{};int handleCount=0;
    if(canEdit){if(u.pointEdit){if(proxy&&proxy->target){handles[0]=SectionXY(frame.Map(proxy->distance,*proxy->target));handleCount=1;}}
        else if(u.edit.stationB-u.edit.stationA>ts::eps){const auto* a=sd::Nearest(u.profile,u.edit.stationA);const auto* b=sd::Nearest(u.profile,u.edit.stationB);if(a&&b&&a->control&&b->control){handles[0]=SectionXY(frame.Map(a->distance,*a->control));handles[1]=SectionXY(frame.Map(b->distance,*b->control));handleCount=2;}}}
    d->PopClipRect();
    int hit=-1;float minDist=22.0f*22.0f;
    std::vector<sd::LabelBox> gripLabels;for(int i=0;i<handleCount;++i)gripLabels.push_back({handles[i].x-22,handles[i].y-14,44,28});
    const sd::LabelBox gripArea{std::max(origin.x+80.0f,tl.x),origin.y+topMargin-4,std::max(1.0f,origin.x+width-4-std::max(origin.x+80.0f,tl.x)),std::max(1.0f,br.y-(origin.y+topMargin-4))};
    const sd::LabelBox gripHeader{origin.x+5.0f+ImGui::CalcTextSize(localization::Tr("section.axis.height")).x+10.0f,origin.y+2.0f,std::max(1.0f,width-ImGui::CalcTextSize(localization::Tr("section.axis.height")).x-20.0f),topMargin-8.0f};
    for(int i=0;i<handleCount;++i){const auto hp=handles[i];if(hp.x<tl.x-.01f||hp.x>br.x+.01f||hp.y<tl.y-.01f||hp.y>br.y+.01f)continue;
        const ImU32 accent=IM_COL32(207,133,33,255);d->AddCircleFilled(hp,8.0f,accent);d->AddCircle(hp,8.0f,IM_COL32_WHITE,0,1.5f);
        const float ax=hp.x>origin.x+width-30?hp.x-16:hp.x+16;const float ay=std::clamp(hp.y,origin.y+topMargin+13,origin.y+height-60);d->AddLine({ax,ay-11},{ax,ay+11},accent,1.5f);d->AddLine({ax-4,ay-7},{ax,ay-11},accent,1.5f);d->AddLine({ax+4,ay-7},{ax,ay-11},accent,1.5f);d->AddLine({ax-4,ay+7},{ax,ay+11},accent,1.5f);d->AddLine({ax+4,ay+7},{ax,ay+11},accent,1.5f);
        char label[256]{};if(u.pointEdit)sprintf_s(label,localization::Tr("P%d target %.2f m"),u.point,u.changed?u.pointHeight:static_cast<double>(s.editorPlan.points[static_cast<unsigned>(u.point-1)].y));else sprintf_s(label,localization::Tr("Control %s"),i==0?"A":"B");
        const auto labelSize=ImGui::CalcTextSize(label);
        auto labelBox=sd::PlaceProfileLabel({hp.x,hp.y},labelSize.x,labelSize.y,gripArea,gripLabels,profileLines);
        if(!labelBox)labelBox=sd::PlaceLabel({hp.x,gripHeader.y+gripHeader.h*.5},labelSize.x,labelSize.y,gripHeader,gripLabels);
        if(const auto box=labelBox)
            d->AddText({static_cast<float>(box->x),static_cast<float>(box->y)},ink,label);
        const float dx=hp.x-mouse.x,dy=hp.y-mouse.y,dist=dx*dx+dy*dy;if(dist<=minDist){hit=i;minDist=dist;}}
    d->PushClipRect(tl,br,true);
    if(hovered&&mouse.x>=tl.x&&mouse.x<=br.x&&mouse.y>=tl.y&&mouse.y<=br.y){const auto* sample=sd::Nearest(u.profile,frame.Distance(mouse.x));if(sample){const float x=static_cast<float>(frame.Map(sample->distance,0).x);d->AddLine({x,tl.y},{x,br.y},IM_COL32(80,65,50,150));}}
    d->PopClipRect();d->AddLine({tl.x,tl.y},{tl.x,br.y},ink);d->AddLine({tl.x,br.y},{br.x,br.y},ink);
    if(hovered&&hit>=0&&ImGui::IsItemActivated()&&u.drag.Begin(frame,mouse.y,handles[hit].y)){u.dragHandle=hit;u.dragA=u.edit.deltaA;u.dragB=u.edit.deltaB;u.dragPoint=u.changed?u.pointHeight:s.editorPlan.points[static_cast<unsigned>(u.point-1)].y;u.dragBoth=ImGui::GetIO().KeyShift;}

    const auto* hoveredSample=hovered&&mouse.x>=tl.x&&mouse.x<=br.x&&mouse.y>=tl.y&&mouse.y<=br.y?sd::Nearest(u.profile,frame.Distance(mouse.x)):nullptr;
    if(hoveredSample){ImGui::Text(localization::Tr("Sample: %.2f m along section"),hoveredSample->distance);
        if(hoveredSample->ground)ImGui::Text(localization::Tr("Existing: %.3f m"),static_cast<double>(*hoveredSample->ground));else ImGui::TextUnformatted(localization::Tr("Existing: unavailable"));
        ImGui::SameLine();if(hoveredSample->target)ImGui::Text(localization::Tr("Planned: %.3f m"),static_cast<double>(*hoveredSample->target));else ImGui::TextUnformatted(localization::Tr("Planned: outside Site / unavailable"));
        if(hoveredSample->ground&&hoveredSample->target)ImGui::Text(localization::Tr("Height difference: %+.3f m"),static_cast<double>(*hoveredSample->target)-*hoveredSample->ground);else ImGui::TextUnformatted(localization::Tr("Height difference: unavailable"));
    }else{ImGui::TextUnformatted(localization::Tr("Move the mouse over the profile to inspect measured heights."));ImGui::TextUnformatted(localization::Tr("Existing: -    Planned: -"));ImGui::TextUnformatted(localization::Tr("Height difference: -"));}
    SectionLegend(localization::Tr("Existing terrain"),ground);SameLineIfFits(ImGui::CalcTextSize(localization::Tr("Planned terrain")).x);SectionLegend(localization::Tr("Planned terrain"),plannedColor);
    SectionLegend(localization::Tr("Fill (raise)"),IM_COL32(50,120,75,255));SameLineIfFits(ImGui::CalcTextSize(localization::Tr("Cut (lower)")).x);SectionLegend(localization::Tr("Cut (lower)"),IM_COL32(168,55,43,255));
    if(canEdit&&!u.pointEdit){SectionLegend(localization::Tr("Green control line: unblended target / virtual crown"),control);
        const auto* a=sd::Nearest(u.profile,u.edit.stationA);const auto* b=sd::Nearest(u.profile,u.edit.stationB);if(handleCount==2&&a&&b&&a->control&&b->control)ImGui::Text(localization::Tr("Control A: %.3f m   |   Control B: %.3f m"),static_cast<double>(*a->control),static_cast<double>(*b->control));
    }else if(canEdit&&u.pointEdit){ImGui::Text(localization::Tr("P%d target: %.3f m"),u.point,u.changed?u.pointHeight:static_cast<double>(s.editorPlan.points[static_cast<unsigned>(u.point-1)].y));ImGui::TextWrapped("%s",localization::Tr("Orange grip: selected Site point represented on the planned curve. Its label gives the actual point target height, not the surface height at that station."));if(!proxy)ImGui::TextWrapped("%s",localization::Tr("This section does not intersect the planned surface. Select a section through the Site."));else if(u.pointGrip.response<.1)ImGui::TextWrapped("%s",localization::Tr("This section has little or no response to the selected point. Move the section closer to that point to see its effect."));}
}
void DrawSectionEditor(const Snapshot& s,ImVec2 display){
    auto& u=sectionUi;const auto& plan=s.editorPlan;
    if(!panelOpen||!sectionOpen||!s.ready||!s.siteEditorOpen||!plan.complete){if(u.active)CloseSection(s);return;}
    const uint64_t site=s.creatingSite?0:s.editingSiteId;
    if(!u.active||u.generation!=s.generation||u.project!=s.selectedNamedProjectId||u.site!=site){if(u.active)CloseSection(s);u.active=true;u.generation=s.generation;u.project=s.selectedNamedProjectId;u.site=site;u.revision=s.revision;u.mode=0;u.fraction=50;u.point=static_cast<int>(s.selectedSitePoint)+1;u.pointEdit=false;u.status.clear();ResetSectionEdit(u,plan);}
    if(u.applyPending&&s.sectionApplyResponse==u.applyPending){u.applyPending=0;u.status=s.sectionApplySuccess?std::string{}:s.sectionMessage;if(s.sectionApplySuccess)ResetSectionEdit(u,plan);}
    if(u.revision!=s.revision){if(u.changed&&!u.applyPending)u.status="Site changed; profile now follows the updated planning.";u.revision=s.revision;ResetSectionEdit(u,plan);}
    if(u.pickPending&&s.sectionPickResponse==u.pickPending){if(s.sectionPickedReference){if(u.pickEnd==0)u.first=s.sectionPickedReference;else u.last=s.sectionPickedReference;ResetSectionEdit(u,plan);}u.status=s.sectionPickedReference?std::string{}:s.sectionMessage;u.pickPending=0;}
    if(u.cache.Accept(s.sectionResponse,s.sectionSurvey)){u.status=s.sectionSurvey?std::string{}:s.sectionMessage;u.dirty=true;u.pointGripReady=false;}
    auto pref=layoutPreferences.section;if(pref.x<0){const auto fit=ui_layout::Fit(layoutPreferences.editor,display.x,display.y,false,false,ui_layout::SiteMinimumWidth);pref.x=static_cast<int>(fit.x+fit.w+16);}
    const bool collapsed=ui_layout::Collapsed(sectionMinimized,placementWindowsMinimized);
    const auto w=ui_layout::FitPlacement(pref,display.x,display.y,false,sectionMinimized,placementWindowsMinimized);
    ImGui::SetNextWindowPos({w.x,w.y},ImGuiCond_Always);ImGui::SetNextWindowSize({w.w,w.h},ImGuiCond_Always);
    ImGui::PushStyleColor(ImGuiCol_WindowBg,{0,0,0,0});ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize,0.0f);
    ImGui::Begin("##EarthworksTerrainSection",nullptr,ImGuiWindowFlags_NoTitleBar|ImGuiWindowFlags_NoResize|ImGuiWindowFlags_NoMove|ImGuiWindowFlags_NoSavedSettings|ImGuiWindowFlags_NoScrollbar|ImGuiWindowFlags_NoScrollWithMouse);
    ImGui::PopStyleVar();ImGui::PopStyleColor();const auto pos=ImGui::GetWindowPos(),size=ImGui::GetWindowSize();DrawSiteEditorPaper(pos,size,collapsed);
    const float titleWidth=ImGui::CalcTextSize(localization::Tr("Terrain Cross Section Editor")).x;
    LayoutGrip("##MoveSection",layoutPreferences.section,w,display,false,false,sectionMove,titleWidth+14.0f,false);
    const float rightGrip=titleWidth+22.0f+InfoIconDiameter();
    if(size.x-80.0f>rightGrip)LayoutGrip("##MoveSectionRight",layoutPreferences.section,w,display,false,false,sectionMove,size.x-80.0f-rightGrip,false,rightGrip);if(!collapsed)LayoutGrip("##ResizeSection",layoutPreferences.section,w,display,false,true,sectionResize,0.0f,false);
    ImGui::GetWindowDrawList()->AddText({pos.x+10,pos.y+27-ImGui::GetTextLineHeight()*.5f},IM_COL32_WHITE,localization::Tr("Terrain Cross Section Editor"));
    ImGui::PushStyleColor(ImGuiCol_Text,{1,1,1,1});ImGui::PushStyleColor(ImGuiCol_Button,{0.66f,0.29f,0.25f,1});ImGui::PushStyleColor(ImGuiCol_ButtonHovered,{0.76f,0.36f,0.32f,1});ImGui::PushStyleColor(ImGuiCol_ButtonActive,{0.57f,0.22f,0.19f,1});
    ImGui::SetCursorScreenPos({pos.x+titleWidth+20,pos.y+27.0f-InfoIconDiameter()*0.5f});GameIconButton("##SectionMainHelp",nullptr,"i##SectionMainHelp",localization::Tr("Terrain Cross Section Editor\nCompare real terrain with the planned Site.\n\nTypical uses:\nInspect embankments, cuttings, ramps and local height differences.\n\nHow to use:\nSelect a section line to inspect the terrain. Drag the planning controls to adjust the planned profile.\n\nApply Changes:\nUpdates the same Site used by the other planning editors. Existing terrain remains unchanged. Undo restores the previous planning.\n\nThis editor is optional. Normal earthworks do not require a terrain section."),{24,24},true,560.0f);
    ImGui::SetCursorScreenPos({pos.x+size.x-72,pos.y+11});ImGui::BeginDisabled(placementWindowsMinimized);if(ImGui::Button("-##SectionMinimize",{26,26}))sectionMinimized=!sectionMinimized;ImGui::EndDisabled();
    ImGui::SetCursorScreenPos({pos.x+size.x-38,pos.y+11});if(ImGui::Button("X##SectionClose",{26,26}))sectionOpen=false;ImGui::PopStyleColor(4);
    if(sectionOpen&&!collapsed&&!sectionMinimized){
        ImGui::SetCursorScreenPos({pos.x+12,pos.y+56});ImGui::PushStyleColor(ImGuiCol_ChildBg,{0,0,0,0});ImGui::BeginChild("##SectionBody",{0,-18},ImGuiChildFlags_None,ImGuiWindowFlags_None);ImGui::PopStyleColor();
        ImGui::PushStyleColor(ImGuiCol_Text,{0.20f,0.145f,0.105f,1});ImGui::PushStyleColor(ImGuiCol_Button,{0.77f,0.64f,0.47f,1});ImGui::PushStyleColor(ImGuiCol_ButtonHovered,{0.86f,0.73f,0.55f,1});ImGui::PushStyleColor(ImGuiCol_ButtonActive,{0.70f,0.56f,0.39f,1});
        ImGui::SetWindowFontScale(1.35f);ImGui::TextUnformatted(s.creatingSite?s.siteDraftName:s.selectedSiteName);ImGui::SetWindowFontScale(1.0f);
        ImGui::Separator();ImGui::TextUnformatted(localization::Tr("Section Selection"));SectionHelp("##SectionSelectionHelp",localization::Tr("Longitudinal: along P1 to P2, or the open Ramp Editor's Anchor to Toward direction. Useful for road and railway gradients.\nTransverse: perpendicular to that direction. Useful for cross slopes and embankment sides.\nCustom: pick start A and end B on the map, including outside the Site.\n\nMoving the section discards any unapplied profile edit, but does not change the Site. Outside this Site only existing terrain is shown."));
        const int oldMode=u.mode;ImGui::BeginDisabled(u.pickPending!=0||u.applyPending!=0||u.drag.active);
        const auto sectionRow=EqualModeButtons({"Longitudinal","Transverse","Custom"});
        if(SelectedModeButton(localization::Label("Longitudinal").c_str(),u.mode==0,sectionRow.Size()))u.mode=0;
        sectionRow.Next(1);if(SelectedModeButton(localization::Label("Transverse").c_str(),u.mode==1,sectionRow.Size()))u.mode=1;
        sectionRow.Next(2);if(SelectedModeButton(localization::Label("Custom").c_str(),u.mode==2,sectionRow.Size()))u.mode=2;
        if(oldMode!=u.mode){ResetSectionEdit(u,plan);u.line.reset();}
        bool movingLine=false;
        if(u.mode!=2){ImGui::Text(localization::Tr("Direction: P%u - P%u"),sectionDirectionFrom+1,sectionDirectionToward+1);ImGui::SetNextItemWidth(std::max(100.0f,ImGui::GetContentRegionAvail().x*.65f));if(ImGui::SliderFloat(localization::Label("Section position (%)").c_str(),&u.fraction,0,100,"%.1f"))ResetSectionEdit(u,plan);movingLine=ImGui::IsItemActive();SectionHelp("##SectionPositionHelp",localization::Tr("Move the section line across the Site (0 to 100%). This selects where to measure; it does not change any target heights or slopes."));
            // Live survey requests are throttled below, with the last complete profile retained.
            u.line=ts::AxisLine(plan,u.mode==0?ts::Mode::Longitudinal:ts::Mode::Transverse,static_cast<double>(u.fraction)/100,sectionDirectionFrom,sectionDirectionToward);
        }else{
            auto pick=[&](int endpoint){auto c=SectionCommand(s,Action::BeginSectionReference);c.sectionPickRequest=++u.serial;if(Enqueue(c)){u.pickPending=c.sectionPickRequest;u.pickEnd=endpoint;pickCancelledByEscape=false;u.status="Click terrain to choose the endpoint.";}else u.status="Command queue busy; try again.";};
            ImGui::BeginDisabled(s.mode!=PickMode::None);if(ImGui::Button(localization::Label("Pick start A on map").c_str()))pick(0);SameLineIfFits(LocalizedButtonWidth("Pick end B on map"));if(ImGui::Button(localization::Label("Pick end B on map").c_str()))pick(1);ImGui::EndDisabled();
            if(u.first)ImGui::Text("A: %.2f / %.2f m",static_cast<double>(u.first->x),static_cast<double>(u.first->z));if(u.last)ImGui::Text("B: %.2f / %.2f m",static_cast<double>(u.last->x),static_cast<double>(u.last->z));
            if(u.first&&u.last){const ts::Line l{ts::XZ(*u.first),ts::XZ(*u.last)};u.line=ts::Valid(l)?std::optional<ts::Line>(l):std::nullopt;}else u.line.reset();
        }
        ImGui::EndDisabled();
        if(u.pickPending&&s.mode==PickMode::SectionReference)u.status=s.sectionMessage;
        if(u.pickPending&&ImGui::Button(localization::Label("Cancel selection").c_str())){Send(Action::CancelPick);}
        SectionTopView(plan,u.line,u.mode,u.pointEdit?u.point:0);
        ImGui::BeginDisabled(!u.line||movingLine||u.pickPending||u.applyPending||u.changed||u.drag.active||s.mode!=PickMode::None||u.cache.Pending());const bool refresh=ImGui::Button(localization::Label("Refresh Terrain").c_str());ImGui::EndDisabled();SectionHelp("##SectionRefreshHelp",localization::Tr("Read the actual terrain again after earthworks or other terrain changes.\nThe sampled heights stay in RAM. Changing target heights alone does not read the terrain again.\nApply or discard an unfinished profile edit before refreshing. No file access or continuous terrain surveying."));
        const auto key=u.line?std::optional<ts::SurveyKey>(ts::Key(s.generation,s.selectedNamedProjectId,site,plan,*u.line)):std::nullopt;
        const double now=ImGui::GetTime();
        if(key&&!u.cache.Pending()&&!u.pickPending&&!u.applyPending&&!u.drag.active&&s.mode==PickMode::None&&(!movingLine||now>=u.nextSurveyTime)){if(auto req=u.cache.Request(*key,refresh,true)){
            u.nextSurveyTime=now+std::clamp(.10+(u.cache.Data()?static_cast<double>(u.cache.Data()->points.size())*.00004:0.0),.10,.30);
            auto c=SectionCommand(s,Action::SurveyTerrainSection);c.sectionRequest=*req;ResetSectionEdit(u,plan);if(!Enqueue(c)){u.cache.Accept(*req,nullptr);u.status="Command queue busy. Use Refresh Terrain.";}}}
        const bool fresh=key&&u.cache.Matches(*key);
        if(u.cache.Pending()&&!u.cache.Data())ImGui::TextUnformatted(localization::Tr("Sampling terrain..."));
        const bool otherDifferent=sectionOtherPreviewValid&&!site_edit_history::Same(site_edit_history::Capture(plan,0,0),site_edit_history::Capture(sectionOtherPreview,0,0));
        if(otherDifferent){ImGui::BeginDisabled(u.changed||u.drag.active||u.applyPending);if(ImGui::Checkbox(localization::Label("Preview other Slope Editor").c_str(),&u.showOther))u.dirty=true;ImGui::EndDisabled();}
        const bool other=otherDifferent&&u.showOther&&!u.changed;
        if(other)ImGui::Text(localization::Tr("Showing %s (apply in that editor first)."),localization::Tr(sectionOtherPreviewName));
        const bool canEdit=s.canApplyUniformRamp&&s.mode==PickMode::None&&!other&&!u.applyPending&&!u.pickPending&&!movingLine&&fresh;
        ImGui::TextUnformatted(localization::Tr("Edit Profile"));SectionHelp("##SectionEditHelp",localization::Tr("Drag the two orange controls vertically to raise or tilt the entire Site along the section. Hold Shift while dragging to raise or lower both together. The perpendicular slope and individual side-slope settings stay unchanged.\n\nOn a custom crown, individual point edits must remain planar.\nThe green line shows the underlying control heights, not the blended ground surface. In individual point mode, the orange grip is placed on the planned curve; its label gives the actual Site point target.\nApply Changes commits one shared Undo step. Discard Preview keeps the original plan. No earthworks start."));
        ImGui::BeginDisabled(!canEdit||u.drag.active);if(ImGui::Checkbox(localization::Label("Edit individual Site point").c_str(),&u.pointEdit))ResetSectionEdit(u,plan);SectionHelp("##SectionPointHelp",localization::Tr("Edit only one Site point instead of the full section profile.\n\nChoose Point P and adjust its target height through the cross-section view.\n\nThis is useful for fine corrections at a single corner without redefining the whole profile."));
        if(u.pointEdit){ImGui::SetNextItemWidth(100.0f);if(ImGui::InputInt(localization::Label("Point P").c_str(),&u.point)){ResetSectionEdit(u,plan);}nameTextEditing|=ImGui::IsItemActive();}
        ImGui::EndDisabled();
        ImGui::TextUnformatted(localization::Tr("Vertical scale"));SectionHelp("##SectionScaleHelp",localization::Tr("Auto fits all measured and planned heights, even deep craters or tall mountains.\n1x, 2x and 3x show a true vertical exaggeration relative to horizontal distance. Both axes remain visible, so very long or flat profiles may use only part of the canvas.\nThe scale is stable during dragging; it expands or scrolls when the handle reaches the edge. Release to restore the selected display scale. The scale never changes the real target heights."));
        ImGui::BeginDisabled(u.drag.active);
        const float scaleAvail=ImGui::GetContentRegionAvail().x,scaleGap=ImGui::GetStyle().ItemSpacing.x;
        const float scaleMin=std::max({LocalizedButtonWidth("Auto"),LocalizedButtonWidth("1x"),LocalizedButtonWidth("2x"),LocalizedButtonWidth("3x")});
        const int scaleColumns=scaleAvail>=4*scaleMin+3*scaleGap?4:scaleAvail>=2*scaleMin+scaleGap?2:1;
        const float scaleWidth=std::max(1.0f,(scaleAvail-(scaleColumns-1)*scaleGap)/scaleColumns);
        const auto scaleLine=[&](int i){if(i%scaleColumns)ImGui::SameLine();};
        if(SelectedModeButton(localization::Label("Auto").c_str(),u.exaggeration==0,{scaleWidth,0}))u.exaggeration=0;
        scaleLine(1);if(SelectedModeButton("1x",u.exaggeration==1,{scaleWidth,0}))u.exaggeration=1;
        scaleLine(2);if(SelectedModeButton("2x",u.exaggeration==2,{scaleWidth,0}))u.exaggeration=2;
        scaleLine(3);if(SelectedModeButton("3x",u.exaggeration==3,{scaleWidth,0}))u.exaggeration=3;
        ImGui::EndDisabled();
        if(u.cache.Data()&&u.line&&!u.pickPending){
            // Never evaluate new horizontal geometry against old survey samples.
            if(fresh||u.cache.SameFootprint(*key))UpdateSectionProfile(u,plan,other?sectionOtherPreview:plan,s.terrainCellSize,other);
            if(!fresh)ImGui::TextUnformatted(u.cache.Pending()||movingLine?localization::Tr("Updating section - showing last measured profile."):localization::Tr("Last measured profile - use Refresh Terrain to update."));
            if(u.displayedSurvey){ImGui::Text(localization::Tr("Section length: %.2f m | Sample spacing: %.2f m"),ts::Length(u.displayedSurvey->line),u.displayedSurvey->spacing);
            SectionHelp("##SectionProfileHelp",localization::Tr("Brown: current measured terrain. Blue: planned target including existing edge transitions and custom side slopes. Green shading: fill. Red: cut.\nThe green control line is shown in edit mode; it is not the final surface.\nSamples are limited by the actual terrain raster; gaps mean unavailable measurements or areas outside the Site.\nThe diagram is a profile preview, not a guarantee of sub-grid final terrain."));
            DrawSectionProfile(u,s,canEdit,std::max(240.0f,size.y-630.0f));
            if(u.error!=custom_slopes::Status::Ok)ImGui::TextWrapped("%s",localization::Tr(custom_slopes::Message(u.error)));}else ImGui::TextUnformatted(localization::Tr("Waiting for the first matching terrain survey."));
        }else if(!u.cache.Pending())ImGui::TextWrapped("%s",localization::Tr("Select a section line to display the terrain profile."));
        ImGui::BeginDisabled(!canEdit||!u.changed||u.error!=custom_slopes::Status::Ok||!u.cache.Data()||u.dirty||u.drag.active);
        if(ImGui::Button(localization::Label("Apply Changes").c_str())){auto c=SectionCommand(s,Action::ApplySectionEdit);c.sectionPickRequest=++u.serial;c.sectionPointEdit=u.pointEdit;c.pointIndex=static_cast<unsigned>(u.point-1);c.slopeValue=u.pointHeight;c.sectionEdit=u.edit;c.sectionRequest.key.line=u.cache.Data()->line;if(Enqueue(c)){u.applyPending=c.sectionPickRequest;u.status="Applying profile...";}else u.status="Command queue busy; try again.";}
        ImGui::EndDisabled();SameLineIfFits(LocalizedButtonWidth("Discard Preview"));ImGui::BeginDisabled(!u.changed||u.applyPending||u.drag.active);if(ImGui::Button(localization::Label("Discard Preview").c_str()))ResetSectionEdit(u,plan);ImGui::EndDisabled();
        if(!u.status.empty())ImGui::TextWrapped("%s",localization::TrMessage(u.status).c_str());
        ImGui::PopStyleColor(4);ImGui::EndChild();
    }
    RememberRect(&sectionRect);sectionRectValid=sectionOpen;ImGui::End();if(!sectionOpen)CloseSection(s);
}
