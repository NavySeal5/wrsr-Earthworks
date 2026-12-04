// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "state_store.h"
#include "slim_work_check.h"
namespace ew::slim {
// No new fields, no new persistent state or recovery protocol.
inline void PauseSite(SavedEarthwork& site,bool review) noexcept {
    site.status=ProjectStatus::Paused;
    site.needsReview=site.needsReview||review;
    site.workRemainderM3=0;
    site.allocatedWorkers=0;site.allocatedMachines=0;site.allocatedRateUnits=0;
}
// Caller has successfully measured all required targets against the saved plan.
// A normal pause retains its existing allowance; review discards ambiguous work.
inline void ResumeMeasured(SavedEarthwork& site,double remaining,bool satisfied) noexcept {
    const auto revised=ReviewProgress(site.totalWorkM3,remaining,satisfied);
    site.totalWorkM3=revised.total;site.progress=revised.progress;
    if(site.needsReview||satisfied)site.workRemainderM3=0;
    site.needsReview=false;
    site.status=satisfied?ProjectStatus::Completed:ProjectStatus::Running;
    if(satisfied){site.allocatedWorkers=0;site.allocatedMachines=0;site.allocatedRateUnits=0;}
}
inline void PreserveReview(DurableState& state) noexcept {
    for(auto& site:state.earthworks)if(site.needsReview&&(site.status==ProjectStatus::Running||site.status==ProjectStatus::Waiting))PauseSite(site,true);
}
}
