// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "terrain_section.h"
namespace ew::terrain_section {
// Value-only request cache for the optional window. Never owns an engine or
// filesystem handle. Only a caller-issued request can perform a native survey.
struct SurveyKey {
    uint64_t generation=0,project=0,site=0;
    Line line{};uint8_t pointCount=0;std::array<Point,MaxSitePoints> points{};
    bool operator==(const SurveyKey& b)const{
        if(pointCount>MaxSitePoints||generation!=b.generation||project!=b.project||site!=b.site||pointCount!=b.pointCount||line.start.x!=b.line.start.x||line.start.z!=b.line.start.z||line.end.x!=b.line.end.x||line.end.z!=b.line.end.z)return false;
        for(unsigned i=0;i<pointCount;++i)if(points[i].x!=b.points[i].x||points[i].z!=b.points[i].z)return false;
        return true;
    }
};
inline SurveyKey Key(uint64_t generation,uint64_t project,uint64_t site,const Plan& plan,Line line){return {generation,project,site,line,plan.pointCount,plan.points};}
struct SurveyRequest {uint64_t id=0;SurveyKey key{};};
class Session {
public:
    // First request, changed horizontal geometry/line, or explicit refresh.
    // Height-only changes reuse the existing samples. Even failed reads do not
    // automatically retry per frame; a user can refresh explicitly.
    std::optional<SurveyRequest> Request(const SurveyKey& key,bool refresh=false,bool retain=false){
        if(!Valid(key.line)||key.pointCount<3||key.pointCount>MaxSitePoints)return {};
        if(!refresh&&key_&&*key_==key)return {};
        key_=key;current_=false;if(!retain){survey_.reset();dataKey_.reset();}pending_=++serial_;return SurveyRequest{pending_,key};
    }
    bool Accept(const SurveyRequest& req,std::shared_ptr<const Survey> survey){
        if(!key_||pending_==0||req.id!=pending_||!(*key_==req.key))return false;
        // A null reply records an unavailable survey, not a pending retry.
        if(survey){survey_=std::move(survey);dataKey_=req.key;current_=true;}pending_=0;return true;
    }
    void Close(){current_=false;key_.reset();dataKey_.reset();survey_.reset();pending_=0;}
    bool Matches(const SurveyKey& key)const{return current_&&dataKey_&&*dataKey_==key&&survey_&&!Pending();}
    bool SameFootprint(const SurveyKey& key)const{if(!dataKey_)return false;auto compare=key;compare.line=dataKey_->line;return *dataKey_==compare;}
    bool Pending()const{return pending_!=0;}
    const std::shared_ptr<const Survey>& Data()const{return survey_;}
private:
    bool current_=false;uint64_t serial_=0,pending_=0;std::optional<SurveyKey> key_,dataKey_;std::shared_ptr<const Survey> survey_;
};
}
