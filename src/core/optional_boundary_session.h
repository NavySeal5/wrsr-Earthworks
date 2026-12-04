// SPDX-License-Identifier: GPL-3.0-only
// Read-only survey lifecycle. No Site status, scheduler, cursor or writer access.
#pragma once
#include "full_site_audit.h"
#include <cstdint>
#include <optional>
#include <utility>

namespace ew::optional_boundary {
enum class State { Disabled, Unavailable, Invalid, Baseline, Phase, Complete };
struct Event { State state; uint64_t site; const char* reason; };
struct Session {
    uint64_t site=0;
    full_site_audit::Survey baseline;
    std::optional<uint64_t> completedAt;
    unsigned phase=0;
};
class Observer {
    std::optional<Session> session_;
    template<class Emit> static void EmitSafe(Emit& emit,Event event) noexcept {
        try { emit(event); } catch (...) {} // reporting is optional too
    }
public:
    uint64_t Site() const noexcept { return session_?session_->site:0; }
    template<class Emit> void Invalidate(const char* reason,Emit emit) noexcept {
        if(!session_)return;
        const auto site=session_->site;
        session_.reset();
        EmitSafe(emit,{State::Invalid,site,reason});
    }
    // One bounded attempt before actual work starts. No late baseline, retry,
    // or return value that could accidentally become a productive condition.
    template<class Layout, class Read, class Emit, class Baseline>
    void Begin(bool enabled,uint64_t site,bool otherActive,const Plan& plan,const TerrainGrid& grid,
               Layout layout,Read read,Emit emit,Baseline report) noexcept {
        if(!enabled)return;
        if(session_||otherActive) {
            Invalidate("concurrent observation or active Site",emit);
            EmitSafe(emit,{State::Unavailable,site,"concurrent observation or active Site"});return;
        }
        try {
            if(!layout()) {EmitSafe(emit,{State::Unavailable,site,"observation layout mismatch"});return;}
            auto base=full_site_audit::Build(plan,grid);
            if(!base.valid){EmitSafe(emit,{State::Unavailable,site,"unsupported survey geometry or 4096-node budget"});return;}
            if(!boundary_audit::Capture(base.layout,grid,read)){EmitSafe(emit,{State::Unavailable,site,"first baseline read failed"});return;}
            auto second=base.layout;
            if(!boundary_audit::Capture(second,grid,read)){EmitSafe(emit,{State::Unavailable,site,"second baseline read failed"});return;}
            const auto stable=boundary_audit::Compare(base.layout,second,0);
            if(!stable.valid||stable.changed!=0){EmitSafe(emit,{State::Invalid,site,"unstable baseline"});return;}
            report(site,base);
            session_=Session{site,std::move(base),std::nullopt,0};
            EmitSafe(emit,{State::Baseline,site,"double baseline captured"});
        } catch (...) {session_.reset();EmitSafe(emit,{State::Unavailable,site,"optional baseline exception"});}
    }
    template<class Grid, class Read, class Emit, class Report>
    void Observe(uint64_t site,bool completed,uint64_t now,Grid grid,Read read,Emit emit,Report report) noexcept {
        if(!session_||session_->site!=site||!completed)return;
        try {
            auto& s=*session_;
            if(!s.completedAt)s.completedAt=now;
            constexpr uint64_t waits[]={0,1000,5000};
            const auto delay=now-*s.completedAt;
            if(s.phase>=3||delay<waits[s.phase])return;
            // Do not call a late first observation "completion", or collapse
            // missed phases into a single later sample. Allow 500 ms jitter.
            if(delay>waits[s.phase]+500){Invalidate("observation phase deadline missed",emit);return;}
            TerrainGrid live{};
            auto end=s.baseline.layout;
            if(!grid(live)||!boundary_audit::Capture(end,live,read)) {Invalidate("final read or layout failed",emit);return;}
            const auto result=full_site_audit::Compare(s.baseline,end);
            if(!result.valid){Invalidate("invalid comparison",emit);return;}
            report(site,s.phase,delay,s.baseline,end,result);
            EmitSafe(emit,{State::Phase,site,"valid observation phase"});
            if(++s.phase==3){session_.reset();EmitSafe(emit,{State::Complete,site,"three measurement phases captured; not terrain safety approval"});}
        } catch (...) {Invalidate("optional observation exception",emit);}
    }
};
}
