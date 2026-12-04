// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "planning.h"
#include "custom_ramp.h"
#include <algorithm>
#include <optional>
#include <vector>

namespace ew::site_edit_history {
// Session-local geometry and optional custom profile. Never stores execution state,
// facility assignments or project settings.
struct Context {
    uint64_t generation=0, project=0, site=0;
    bool operator==(const Context& rhs) const noexcept {
        return generation==rhs.generation&&project==rhs.project&&site==rhs.site;
    }
};
struct Geometry {
    std::array<Point,MaxSitePoints> points{};
    uint8_t count=0;
    unsigned selected=0;
    uint32_t mask=0;
    std::shared_ptr<const custom_slopes::Profile> customSlopes;
};
inline Geometry Capture(const Plan& plan,unsigned selected,uint32_t mask) noexcept {
    return {plan.points,plan.pointCount,selected,mask,plan.customSlopes};
}
inline bool Same(const Geometry& a,const Geometry& b) noexcept {
    if(a.count!=b.count||a.count>MaxSitePoints||bool(a.customSlopes)!=bool(b.customSlopes))return false;
    if(a.customSlopes&&(a.customSlopes->requested!=b.customSlopes->requested||a.customSlopes->originalGround!=b.customSlopes->originalGround))return false;
    for(unsigned i=0;i<a.count;++i) {
        const auto& p=a.points[i];const auto& q=b.points[i];
        if(p.x!=q.x||p.y!=q.y||p.z!=q.z)return false;
    }
    return true;
}
inline bool RestoreGeometry(const Geometry& geometry,Plan* candidate) {
    if(!candidate||!candidate->complete||geometry.count<3||geometry.count>MaxSitePoints)return false;
    for(unsigned i=0;i<geometry.count;++i) {
        const auto& p=geometry.points[i];
        if(!std::isfinite(p.x)||!std::isfinite(p.y)||!std::isfinite(p.z)||std::abs(p.y)>=100000.0f)return false;
    }
    Plan next=*candidate;
    next.points=geometry.points;next.pointCount=geometry.count;next.first=true;
    next.RefreshBounds();
    next.customSlopes=geometry.customSlopes;
    if(next.customSlopes)next.ground=next.customSlopes->originalGround;
    if(!ValidFootprint(next)||!custom_slopes::Matches(next))return false;
    *candidate=next;
    return true;
}
class History {
public:
    static constexpr size_t Limit=32;
    void Sync(std::optional<Context> context) {
        if(!context||!context_||!(*context==*context_)) { undo_.clear();redo_.clear(); }
        context_=context;
    }
    void Record(const Geometry& before,const Geometry& after) {
        if(!context_||Same(before,after))return;
        Push(undo_,before);redo_.clear();
    }
    bool CanUndo() const noexcept {return !undo_.empty();}
    bool CanRedo() const noexcept {return !redo_.empty();}
    const Geometry* Peek(bool redo) const noexcept {
        const auto& stack=redo?redo_:undo_;
        return stack.empty()?nullptr:&stack.back();
    }
    // Call only after validation; on failed validation neither stack changes.
    bool Accept(bool redo,const Geometry& current) {
        auto& from=redo?redo_:undo_;auto& to=redo?undo_:redo_;
        if(!context_||from.empty())return false;
        Push(to,current);from.pop_back();return true;
    }
private:
    static void Push(std::vector<Geometry>& stack,const Geometry& geometry) {
        if(stack.size()==Limit)stack.erase(stack.begin());
        stack.push_back(geometry);
    }
    std::optional<Context> context_;
    std::vector<Geometry> undo_,redo_;
};
}
