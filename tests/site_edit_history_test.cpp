// SPDX-License-Identifier: GPL-3.0-only
#include "../src/core/site_edit_history.h"
#include <cassert>
#include <iostream>
#include <limits>
using namespace ew;
using namespace ew::site_edit_history;
namespace {
Plan Sample() {
    Plan p{};p.first=true;p.complete=true;p.pointCount=4;
    p.points[0]={0,30,0};p.points[1]={100,42,0};p.points[2]={100,42,100};p.points[3]={0,30,100};
    p.ground.fill(20.0f);p.RefreshBounds();return p;
}
}
int main() {
    unsigned n=0;auto check=[&](bool ok){assert(ok);++n;};
    auto p=Sample();const Context key{1,1,0};
    site_edit_history::History h;
    const auto a=Capture(p,0,1);p.points[1].y=50;p.RefreshBounds();const auto b=Capture(p,1,2);
    check(!Same(a,b));check(!h.CanUndo()&&!h.CanRedo());h.Record(a,b);check(!h.CanUndo());
    h.Sync(key);h.Record(a,a);check(!h.CanUndo());h.Record(a,b);check(h.CanUndo()&&!h.CanRedo());
    check(Same(*h.Peek(false),a));check(h.Peek(false)->mask==1&&h.Peek(false)->selected==0);
    Plan restored=p;restored.safeAngles=SafeAnglesMode::Roads;restored.ground.fill(99.0f);
    check(RestoreGeometry(*h.Peek(false),&restored));check(Same(Capture(restored,0,1),a));
    check(restored.safeAngles==SafeAnglesMode::Roads&&restored.ground.front()==99.0f);
    check(restored.target==30.0f&&restored.triangleCount==2);
    check(h.Accept(false,b));check(!h.CanUndo()&&h.CanRedo());check(Same(*h.Peek(true),b));
    check(RestoreGeometry(*h.Peek(true),&restored));check(restored.points[1].y==50.0f);
    check(h.Accept(true,a));check(h.CanUndo()&&!h.CanRedo());check(!h.Accept(true,b));
    check(h.Accept(false,b));h.Record(a,a);check(h.CanRedo());
    auto c=a;c.points[0].y=40;c.points[3].y=40;c.mask=9;
    h.Record(a,c);check(h.CanUndo()&&!h.CanRedo());check(Same(*h.Peek(false),a));
    auto d=c;d.points[0].x=-10;h.Record(c,d);check(Same(*h.Peek(false),c));
    auto e=d;e.points[4]=e.points[3];e.points[3]={50,42,100};e.count=5;h.Record(d,e);
    check(RestoreGeometry(e,&restored)&&restored.pointCount==5);check(Same(*h.Peek(false),d));
    check(h.Accept(false,e));check(Same(*h.Peek(false),c));check(Same(*h.Peek(true),e));
    h.Sync(key);check(h.CanUndo()&&h.CanRedo());h.Sync(Context{1,1,2});check(!h.CanUndo()&&!h.CanRedo());
    h.Record(a,b);h.Sync(Context{1,2,2});check(!h.CanUndo());h.Record(a,b);h.Sync(Context{2,2,2});check(!h.CanUndo());
    h.Record(a,b);h.Sync(std::nullopt);check(!h.CanUndo());
    h.Sync(key);auto prev=a;for(unsigned i=1;i<=40;++i){auto next=prev;next.points[1].y=42.0f+static_cast<float>(i);h.Record(prev,next);prev=next;}
    unsigned undos=0;while(h.CanUndo()){const auto next=*h.Peek(false);check(h.Accept(false,prev));prev=next;++undos;}
    check(undos==32&&prev.points[1].y==50.0f);unsigned redos=0;while(h.CanRedo()){const auto next=*h.Peek(true);check(h.Accept(true,prev));prev=next;++redos;}
    check(redos==32&&prev.points[1].y==82.0f);
    restored=Sample();const auto original=Capture(restored,0,1);auto invalid=a;invalid.count=2;check(!RestoreGeometry(invalid,&restored));
    invalid=a;invalid.count=33;check(!RestoreGeometry(invalid,&restored));invalid=a;invalid.points[1].x=0;check(!RestoreGeometry(invalid,&restored));
    invalid=a;invalid.points[1].y=std::numeric_limits<float>::infinity();check(!RestoreGeometry(invalid,&restored));
    invalid=a;invalid.points[1].y=100000.0f;check(!RestoreGeometry(invalid,&restored));
    invalid=a;std::swap(invalid.points[1],invalid.points[2]);check(!RestoreGeometry(invalid,&restored));
    check(Same(Capture(restored,0,1),original));check(!RestoreGeometry(a,nullptr));
    restored.complete=false;check(!RestoreGeometry(a,&restored));
    auto differentSelection=a;differentSelection.selected=3;differentSelection.mask=8;check(Same(a,differentSelection));
    h.Sync(std::nullopt);h.Sync(key);h.Record(a,b);const auto pending=*h.Peek(false);
    // Runtime must not Accept after an unsuccessful revalidation.
    check(h.CanUndo()&&!h.CanRedo()&&Same(*h.Peek(false),pending));
    std::cout<<n<<"/"<<n<<" site edit history checks PASS\n";
}
