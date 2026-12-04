// SPDX-License-Identifier: GPL-3.0-only
#include "blueprints.h"
#include "precision_dimensions.h"
#include <algorithm>
#include <atomic>
#include <charconv>
#include <chrono>
#include <cerrno>
#include <fstream>
#include <iomanip>
#include <limits>
#include <locale>
#include <map>
#include <sstream>
#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#endif

namespace ew::blueprints {
namespace {
constexpr size_t MaxFile=4*1024*1024;
constexpr size_t MaxDescription=4096;
bool Fail(std::string& e,const char* s){e=s;return false;}
// UTF-8 validation also prevents truncating a multi-byte name at a file boundary.
bool Utf8(std::string_view s){
    for(size_t i=0;i<s.size();){
        const auto c=static_cast<unsigned char>(s[i++]);
        if(c<0x80)continue;
        unsigned n=0,v=0,min=0;
        if(c>=0xc2&&c<=0xdf){n=1;v=c&31u;min=0x80;}
        else if(c>=0xe0&&c<=0xef){n=2;v=c&15u;min=0x800;}
        else if(c>=0xf0&&c<=0xf4){n=3;v=c&7u;min=0x10000;}
        else return false;
        if(n>s.size()-i)return false;
        while(n--){const auto b=static_cast<unsigned char>(s[i++]);if((b&0xc0u)!=0x80u)return false;v=(v<<6)|(b&63u);}
        if(v<min||v>0x10ffffu||(v>=0xd800u&&v<=0xdfffu))return false;
    }return true;
}
bool Name(std::string_view s){
    if(s.empty()||s.size()>MaxSavedNameBytes||!Utf8(s))return false;
    bool content=false;
    for(unsigned char c:s){if(c<0x20||c==0x7f)return false;content|=c!=' ';}return content;
}
std::string Fold(std::string s){for(char& c:s)if(c>='A'&&c<='Z')c=static_cast<char>(c-'A'+'a');return s;}
bool Height(double h){return std::isfinite(h)&&std::abs(h)<100000.0;}
bool Store(Point& p,double x,double y,double z){
    if(!Height(y)||!precision_dimensions::StoreXZ(p,x,z))return false;
    p.y=static_cast<float>(y);return Height(p.y);
}
bool Capture(const Plan& p,std::string_view name,Point ref,Site& s,std::string& error){
    if(!p.complete||!ValidFootprint(p)||!Name(name))return Fail(error,"Complete a valid named Site first.");
    s.name=name;s.safeAngles=p.safeAngles;s.grades=custom_slopes::Requested(p);
    for(unsigned i=0;i<p.pointCount;++i){const auto& a=p.points[i];s.points.push_back({double(a.x)-ref.x,double(a.y)-ref.y,double(a.z)-ref.z});}return true;
}
bool BuildGeometry(const Blueprint& b,const Placement& at,std::vector<Plan>& out,std::string& e){
    if(!std::isfinite(at.x)||!std::isfinite(at.z)||!std::isfinite(at.rotationDegrees)||!Height(at.relative?at.targetHeight:b.reference.y))return Fail(e,"Invalid placement reference.");
    const double angle=precision_dimensions::NormalizeDegrees(at.rotationDegrees)*precision_dimensions::Pi/180.0;
    const double c=std::cos(angle),s=std::sin(angle),h=at.relative?at.targetHeight:b.reference.y;
    std::vector<Plan> plans;
    for(const auto& site:b.sites){
        Plan p{};p.first=p.complete=true;p.safeAngles=site.safeAngles;p.pointCount=static_cast<uint8_t>(site.points.size());
        for(size_t i=0;i<site.points.size();++i){const auto& q=site.points[i];
            if(!Store(p.points[i],at.x+c*q.x-s*q.z,h+q.y,at.z+s*q.x+c*q.z))return Fail(e,"Placement coordinates or height are invalid.");}
        p.RefreshBounds();if(!ValidFootprint(p))return Fail(e,"Placement is not a valid Site outline.");
        plans.push_back(std::move(p));
    }out=std::move(plans);return true;
}
template<class T> uint64_t NextId(const std::vector<T>& v){uint64_t id=1;for(const auto& x:v){if(x.id==std::numeric_limits<uint64_t>::max())return 0;id=std::max(id,x.id+1);}return id;}
// Small, dependency-free JSON reader for this value-only schema. Object order
// is not significant. Unknown object members are harmless in version 1.
struct J {
    enum class T { Num,Str,Arr,Obj,Other }; T type=T::Other;
    double n=0;std::string s;std::vector<J> a;std::map<std::string,J> o;
};
void Codepoint(std::string& s,unsigned v){
    if(v<0x80)s+=static_cast<char>(v);
    else if(v<0x800){s+=static_cast<char>(0xc0|(v>>6));s+=static_cast<char>(0x80|(v&63));}
    else if(v<0x10000){s+=static_cast<char>(0xe0|(v>>12));s+=static_cast<char>(0x80|((v>>6)&63));s+=static_cast<char>(0x80|(v&63));}
    else {s+=static_cast<char>(0xf0|(v>>18));s+=static_cast<char>(0x80|((v>>12)&63));s+=static_cast<char>(0x80|((v>>6)&63));s+=static_cast<char>(0x80|(v&63));}
}
struct Parser {
    std::string_view input;size_t p=0;
    void Ws(){while(p<input.size()&&(input[p]==' '||input[p]=='\t'||input[p]=='\r'||input[p]=='\n'))++p;}
    bool Eat(char c){Ws();if(p==input.size()||input[p]!=c)return false;++p;return true;}
    bool Hex(unsigned& v){v=0;for(int i=0;i<4;++i){if(p==input.size())return false;char c=input[p++];unsigned n=0;if(c>='0'&&c<='9')n=static_cast<unsigned>(c-'0');else if(c>='a'&&c<='f')n=static_cast<unsigned>(c-'a'+10);else if(c>='A'&&c<='F')n=static_cast<unsigned>(c-'A'+10);else return false;v=(v<<4)|n;}return true;}
    bool String(std::string& s){
        if(!Eat('"'))return false;
        while(p<input.size()){
            char c=input[p++];if(c=='"')return Utf8(s);if(static_cast<unsigned char>(c)<32)return false;
            if(c!='\\'){s+=c;continue;}if(p==input.size())return false;c=input[p++];
            switch(c){case '"':case '\\':case '/':s+=c;break;case 'b':s+='\b';break;case 'f':s+='\f';break;case 'n':s+='\n';break;case 'r':s+='\r';break;case 't':s+='\t';break;
            case 'u':{unsigned v=0;if(!Hex(v))return false;if(v>=0xd800&&v<=0xdbff){if(p+2>input.size()||input.substr(p,2)!="\\u")return false;p+=2;unsigned lo=0;if(!Hex(lo)||lo<0xdc00||lo>0xdfff)return false;v=0x10000+((v-0xd800)<<10)+(lo-0xdc00);}else if(v>=0xdc00&&v<=0xdfff)return false;Codepoint(s,v);break;}
            default:return false;}
        }return false;
    }
    bool Digit(){return p<input.size()&&input[p]>='0'&&input[p]<='9';}
    bool Value(J& j,unsigned depth=0){
        Ws();if(p==input.size()||depth>12)return false;const char c=input[p];
        if(c=='"'){j.type=J::T::Str;return String(j.s);}
        if(c=='['){++p;j.type=J::T::Arr;if(Eat(']'))return true;do{J v;if(!Value(v,depth+1))return false;j.a.push_back(std::move(v));}while(Eat(','));return Eat(']');}
        if(c=='{'){++p;j.type=J::T::Obj;if(Eat('}'))return true;do{std::string k;J v;if(!String(k)||!Eat(':')||!Value(v,depth+1)||!j.o.emplace(std::move(k),std::move(v)).second)return false;}while(Eat(','));return Eat('}');}
        for(std::string_view token:{"true","false","null"})if(input.substr(p,token.size())==token){p+=token.size();return true;}
        const size_t start=p;if(c=='-')++p;if(!Digit())return false;
        if(input[p]=='0')++p;else while(Digit())++p;
        if(p<input.size()&&input[p]=='.'){++p;if(!Digit())return false;while(Digit())++p;}
        if(p<input.size()&&(input[p]=='e'||input[p]=='E')){++p;if(p<input.size()&&(input[p]=='+'||input[p]=='-'))++p;if(!Digit())return false;while(Digit())++p;}
        j.type=J::T::Num;const auto r=std::from_chars(input.data()+start,input.data()+p,j.n,std::chars_format::general);
        return r.ec==std::errc{}&&r.ptr==input.data()+p&&std::isfinite(j.n);
    }
};
const J* Field(const J& j,const char* key,J::T t){if(j.type!=J::T::Obj)return nullptr;auto i=j.o.find(key);return i!=j.o.end()&&i->second.type==t?&i->second:nullptr;}
bool Triple(const J& j,Offset& o){if(j.type!=J::T::Arr||j.a.size()!=3)return false;for(const auto& v:j.a)if(v.type!=J::T::Num)return false;o={j.a[0].n,j.a[1].n,j.a[2].n};return true;}
void Quote(std::ostream& out,std::string_view s){out<<'"';for(unsigned char c:s){if(c=='"'||c=='\\')out<<'\\'<<static_cast<char>(c);else if(c<32){constexpr char hex[]="0123456789abcdef";out<<"\\u00"<<hex[c>>4]<<hex[c&15];}else out<<static_cast<char>(c);}out<<'"';}
std::string FileStem(std::string name,localization::Language language){
    for(char& c:name)if(c=='<'||c=='>'||c==':'||c=='"'||c=='/'||c=='\\'||c=='|'||c=='?'||c=='*')c='_';
    while(!name.empty()&&(name.back()=='.'||name.back()==' '))name.pop_back();
    if(name.empty())name=localization::Translate("name.blueprint",language);
    // Prefix keeps Windows reserved device names legal, including CON.txt.
    const auto base=Fold(name.substr(0,name.find('.')));
    if(base=="con"||base=="prn"||base=="aux"||base=="nul"||base=="conin$"||base=="conout$"||
       ((base.size()==4)&&(base.substr(0,3)=="com"||base.substr(0,3)=="lpt")))name=std::string(localization::Translate("name.blueprint",language))+" - "+name;
    return name;
}
}

bool Validate(const Blueprint& b,std::string& e){
    e.clear();if(!Name(b.name)||b.description.size()>MaxDescription||!Utf8(b.description))return Fail(e,"Invalid Blueprint name or description.");
    if((b.kind!=Kind::Site&&b.kind!=Kind::Project)||b.sites.size()>MaxSavedEarthworks||b.sites.empty()||(b.kind==Kind::Site&&b.sites.size()!=1))return Fail(e,"Invalid Blueprint type or Site count.");
    if(!std::isfinite(b.reference.x)||!std::isfinite(b.reference.z)||!Height(b.reference.y)
        ||(b.referenceHeightOffset&&!std::isfinite(*b.referenceHeightOffset)))return Fail(e,"Invalid Blueprint reference.");
    std::vector<std::string> names;
    for(const auto& s:b.sites){
        if(!Name(s.name)||s.points.size()<3||s.points.size()>MaxSitePoints||static_cast<unsigned>(s.safeAngles)>static_cast<unsigned>(SafeAnglesMode::Vanilla))return Fail(e,"Invalid Site name, outline or safe-angle setting.");
        const auto key=Fold(s.name);if(std::find(names.begin(),names.end(),key)!=names.end())return Fail(e,"Duplicate Site name in Blueprint.");names.push_back(key);
        for(size_t i=0;i<s.grades.size();++i)if(!std::isfinite(s.grades[i])||s.grades[i]<0||(i>=s.points.size()&&s.grades[i]!=0))return Fail(e,"Invalid custom edge slope.");
    }
    const auto& anchor=b.sites.front().points.front();if(anchor.x!=0||anchor.y!=0||anchor.z!=0)return Fail(e,"Blueprint reference must be the first Site point.");
    std::vector<Plan> test;return BuildGeometry(b,{b.reference.x,b.reference.z,0,0,false},test,e);
}
bool CaptureSite(const Plan& p,std::string_view siteName,std::string_view blueprintName,Blueprint& out,std::string& e){
    Blueprint b{};b.name=blueprintName;b.reference=p.points[0];b.sites.emplace_back();if(!Capture(p,siteName,b.reference,b.sites.back(),e))return false;
    float ground=0;if(p.GroundAt(b.reference.x,b.reference.z,&ground))b.referenceHeightOffset=double(b.reference.y)-ground;
    if(!Validate(b,e))return false;
    out=std::move(b);return true;
}
bool CaptureProject(const DurableState& state,uint64_t id,std::string_view name,Blueprint& out,std::string& e){
    if(std::none_of(state.projects.begin(),state.projects.end(),[&](const SavedProject& p){return p.id==id;}))return Fail(e,"Project not found.");
    Blueprint b{};b.kind=Kind::Project;b.name=name;
    for(const auto& s:state.earthworks)if(s.projectId==id){if(b.sites.empty())b.reference=s.plan.points[0];b.sites.emplace_back();if(!Capture(s.plan,s.name,b.reference,b.sites.back(),e))return false;
        if(b.sites.size()==1){float ground=0;if(s.plan.GroundAt(b.reference.x,b.reference.z,&ground))b.referenceHeightOffset=double(b.reference.y)-ground;}}
    if(!Validate(b,e))return false;
    out=std::move(b);return true;
}
bool Geometry(const Blueprint& b,const Placement& at,std::vector<Plan>& out,std::string& e){return Validate(b,e)&&BuildGeometry(b,at,out,e);}
std::string FreeCopyName(std::string_view base,const std::vector<std::string>& used,bool copySuffix,localization::Language language){
    const auto exists=[&](const std::string& value){return std::any_of(used.begin(),used.end(),[&](const std::string& other){return Fold(other)==Fold(value);});};
    for(size_t i=0;;++i){
        std::string suffix=copySuffix?localization::Translate("name.copy_suffix",language):"";
        if(i)suffix+=" ("+std::to_string(i+1)+")";
        std::string name(base.substr(0,MaxSavedNameBytes-suffix.size()));
        while(!name.empty()&&!Utf8(name))name.pop_back();
        if(name.empty())name=localization::Translate("name.blueprint",language);
        name+=suffix;
        if(!exists(name))return name;
    }
}
Result Instantiate(DurableState& state,const Blueprint& b,const Placement& at,uint64_t destination,std::string_view name,const Sample& sample,const ValidatePlan& validate,std::string_view newProjectName){
    Result r{};std::vector<Plan> plans;
    if(!Geometry(b,at,plans,r.error))return r;
    if(!Name(name)||!sample||!validate){r.error="Enter a valid copy name and select a placement.";return r;}
    if(state.earthworks.size()>MaxSavedEarthworks||plans.size()>MaxSavedEarthworks-state.earthworks.size()){r.error="Site limit reached.";return r;}
    const bool project=b.kind==Kind::Project;
    const bool createProject=destination==0;
    const std::string projectName(project?name:newProjectName);
    if(createProject){
        if(!Name(projectName)){r.error="Enter a new Project name.";return r;}
        if(state.projects.size()>=MaxSavedProjects){r.error="Project limit reached.";return r;}
        for(const auto& p:state.projects)if(Fold(p.name)==Fold(projectName)){r.error="Project name already exists.";return r;}
        destination=NextId(state.projects);
    }else if(std::none_of(state.projects.begin(),state.projects.end(),[&](const SavedProject& p){return p.id==destination;})){r.error="Select a destination Project.";return r;}
    std::vector<std::string> used;
    for(const auto& s:state.earthworks)if(s.projectId==destination)used.push_back(s.name);
    if(!project&&std::any_of(used.begin(),used.end(),[&](const std::string& n){return Fold(n)==Fold(std::string(name));})){r.error="Site name already exists.";return r;}
    const auto next=NextId(state.earthworks);if(!destination||!next||plans.size()-1>std::numeric_limits<uint64_t>::max()-next){r.error="No available ID.";return r;}
    std::vector<SavedEarthwork> copies;copies.reserve(plans.size());
    for(size_t i=0;i<plans.size();++i){auto& p=plans[i];if(!sample(p)){r.error="Could not sample destination terrain.";return r;}
        const auto status=custom_slopes::Attach(p,b.sites[i].grades);if(status!=custom_slopes::Status::Ok){r.error=custom_slopes::Message(status);return r;}
        if(!validate(p,r.error)){if(r.error.empty())r.error="Placement not accepted.";return r;}
        SavedEarthwork site{};site.id=next+static_cast<uint64_t>(i);site.projectId=destination;
        site.name=project?FreeCopyName(b.sites[i].name,used,false):std::string(name);used.push_back(site.name);
        site.status=ProjectStatus::Queued;site.plan=std::move(p);copies.push_back(std::move(site));
    }
    auto projects=state.projects;auto sites=state.earthworks;
    if(createProject){SavedProject p{};p.id=destination;p.name=projectName;projects.push_back(std::move(p));}
    for(auto& site:copies){r.siteIds.push_back(site.id);sites.push_back(std::move(site));}
    state.projects.swap(projects);state.earthworks.swap(sites);state.selectedProjectId=destination;state.nextSiteNumber+=static_cast<uint32_t>(r.siteIds.size());r.projectId=destination;r.ok=true;return r;
}
bool Encode(const Blueprint& b,std::string& out,std::string& e){
    if(!Validate(b,e))return false;
    std::ostringstream s;s.imbue(std::locale::classic());s<<std::setprecision(std::numeric_limits<double>::max_digits10);
    s<<"{\n  \"format\": \"earthworks-blueprint\",\n  \"version\": 1,\n  \"kind\": \""<<(b.kind==Kind::Site?"site":"project")<<"\",\n  \"name\": ";Quote(s,b.name);s<<",\n  \"description\": ";Quote(s,b.description);
    s<<",\n  \"reference\": ["<<b.reference.x<<", "<<b.reference.y<<", "<<b.reference.z<<"],\n  \"referenceHeightOffset\": ";
    if(b.referenceHeightOffset)s<<*b.referenceHeightOffset;else s<<"null";
    s<<",\n  \"sites\": [\n";
    for(size_t i=0;i<b.sites.size();++i){const auto& a=b.sites[i];if(i)s<<",\n";s<<"    {\"name\": ";Quote(s,a.name);s<<", \"safeAngles\": "<<static_cast<unsigned>(a.safeAngles)<<", \"points\": [\n";
        for(size_t j=0;j<a.points.size();++j){const auto& p=a.points[j];if(j)s<<",\n";s<<"      ["<<p.x<<", "<<p.y<<", "<<p.z<<"]";}s<<"\n    ], \"sideGrades\": [";
        for(size_t j=0;j<a.points.size();++j){if(j)s<<", ";s<<a.grades[j];}s<<"]}";
    }s<<"\n  ]\n}\n";out=s.str();return true;
}
bool Decode(std::string_view input,Blueprint& out,std::string& e){
    if(input.size()>MaxFile)return Fail(e,"Blueprint file is too large.");
    if(input.substr(0,3)=="\xef\xbb\xbf")input.remove_prefix(3);
    Parser p{input};J j;if(!p.Value(j)){return Fail(e,"Invalid Blueprint JSON.");}p.Ws();if(p.p!=input.size())return Fail(e,"Unexpected content after Blueprint.");
    const auto* fmt=Field(j,"format",J::T::Str);const auto* ver=Field(j,"version",J::T::Num);const auto* kind=Field(j,"kind",J::T::Str);
    const auto* name=Field(j,"name",J::T::Str);const auto* desc=Field(j,"description",J::T::Str);const auto* ref=Field(j,"reference",J::T::Arr);const auto* sites=Field(j,"sites",J::T::Arr);
    if(!fmt||fmt->s!="earthworks-blueprint"||!ver||ver->n!=1)return Fail(e,"Unsupported Blueprint format or version.");
    if(!kind||(kind->s!="site"&&kind->s!="project")||!name||!desc||!ref||!sites||sites->a.size()>MaxSavedEarthworks)return Fail(e,"Invalid Blueprint fields.");
    Blueprint b{};b.kind=kind->s=="site"?Kind::Site:Kind::Project;b.name=name->s;b.description=desc->s;Offset anchor{};
    if(!Triple(*ref,anchor)||!Store(b.reference,anchor.x,anchor.y,anchor.z))return Fail(e,"Invalid reference.");
    if(const auto* offset=Field(j,"referenceHeightOffset",J::T::Num))b.referenceHeightOffset=offset->n;
    for(const auto& v:sites->a){const auto* n=Field(v,"name",J::T::Str);const auto* mode=Field(v,"safeAngles",J::T::Num);const auto* pts=Field(v,"points",J::T::Arr);const auto* g=Field(v,"sideGrades",J::T::Arr);
        if(!n||!mode||mode->n<0||mode->n>2||std::floor(mode->n)!=mode->n||!pts||!g||pts->a.size()>MaxSitePoints||g->a.size()!=pts->a.size())return Fail(e,"Invalid Site fields.");
        Site s{};s.name=n->s;s.safeAngles=static_cast<SafeAnglesMode>(static_cast<unsigned>(mode->n));
        for(size_t i=0;i<pts->a.size();++i){Offset q{};if(!Triple(pts->a[i],q)||g->a[i].type!=J::T::Num)return Fail(e,"Invalid Site point or grade.");s.points.push_back(q);s.grades[i]=g->a[i].n;}b.sites.push_back(std::move(s));
    }
    if(!Validate(b,e))return false;
    out=std::move(b);return true;
}
std::filesystem::path LibraryRoot(const std::filesystem::path& plugins){return plugins/"Blueprints";}
namespace {
bool Redirected(const std::filesystem::path& path){
#ifdef _WIN32
    const auto attrs=GetFileAttributesW(path.c_str());
    return attrs!=INVALID_FILE_ATTRIBUTES&&(attrs&FILE_ATTRIBUTE_REPARSE_POINT)!=0;
#else
    std::error_code ec;return std::filesystem::is_symlink(std::filesystem::symlink_status(path,ec));
#endif
}
bool PublishNew(const std::filesystem::path& folder,const std::string& name,const std::string& bytes,std::filesystem::path& path,std::string& e,localization::Language language){
    namespace fs=std::filesystem;std::error_code ec;
    if(!fs::is_directory(folder,ec)||ec)return Fail(e,"Select an existing destination directory.");
    // Reserve a private temporary directory on the same filesystem. Publish the
    // completed file without replacing an existing Blueprint, then remove temp.
    static std::atomic<unsigned> sequence{0};
    fs::path tmp;
    for(unsigned i=0;i<20;++i){tmp=folder/(".ew-tmp-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count())+"-"+std::to_string(sequence++));ec.clear();if(fs::create_directory(tmp,ec))break;tmp.clear();}
    if(tmp.empty())return Fail(e,"Could not create temporary Blueprint file.");
    struct Cleanup{fs::path p;~Cleanup(){std::error_code ignore;fs::remove(p/"blueprint.tmp",ignore);fs::remove(p,ignore);}} cleanup{tmp};
    const auto file=tmp/"blueprint.tmp";{std::ofstream f(file,std::ios::binary);if(!f)return Fail(e,"Could not open Blueprint file.");f.write(bytes.data(),static_cast<std::streamsize>(bytes.size()));f.close();if(!f)return Fail(e,"Could not write Blueprint file.");}
    const auto stem=FileStem(name,language);
    for(unsigned i=0;i<10000;++i){const auto candidate=folder/fs::u8path(stem+(i?" ("+std::to_string(i+1)+")":"")+".ewblueprint");
#ifdef _WIN32
        if(MoveFileW(file.c_str(),candidate.c_str())){path=candidate;return true;}
        const auto code=GetLastError();
        if(code!=ERROR_ALREADY_EXISTS&&code!=ERROR_FILE_EXISTS)return Fail(e,"Could not publish Blueprint file.");
#else
        if(::link(file.c_str(),candidate.c_str())==0){path=candidate;return true;}
        if(errno!=EEXIST)return Fail(e,"Could not publish Blueprint file.");
#endif
    }return Fail(e,"Could not find a free Blueprint filename.");
}
}
bool PrepareLibrary(const std::filesystem::path& dataDirectory,
                    const std::vector<std::filesystem::path>& legacyPluginDirectories,std::string& error){
    namespace fs=std::filesystem;
    error.clear();
    if(dataDirectory.empty()||!dataDirectory.is_absolute())return Fail(error,"Blueprint storage is unavailable.");
    const auto root=LibraryRoot(dataDirectory);
    const auto marker=root/".migration-v1-complete";
    const auto fail=[&](){return Fail(error,"Could not migrate existing Blueprints. Original files are retained.");};
    std::error_code ec;
    if(Redirected(root))return Fail(error,"Blueprint root is a redirected directory.");
    for(const char* type:{"Sites","Projects"}){
        const auto folder=root/type;
        if(Redirected(folder))return Fail(error,"Blueprint directory is redirected.");
        fs::create_directories(folder,ec);if(ec)return Fail(error,"Could not create Blueprint directory.");
    }
    if(fs::is_directory(marker,ec))return true;
    ec.clear();if(fs::exists(marker,ec)||ec)return fail();
    auto sameBytes=[](const fs::path& a,const fs::path& b){
        std::error_code status;
        const auto sizeA=fs::file_size(a,status);if(status)return false;
        const auto sizeB=fs::file_size(b,status);if(status||sizeA!=sizeB)return false;
        std::ifstream left(a,std::ios::binary),right(b,std::ios::binary);
        if(!left||!right)return false;
        char x[8192],y[8192];
        auto remaining=sizeA;
        while(remaining){
            const auto count=static_cast<std::streamsize>(std::min<uintmax_t>(remaining,sizeof(x)));
            if(!left.read(x,count)||!right.read(y,count)||!std::equal(x,x+count,y))return false;
            remaining-=static_cast<uintmax_t>(count);
        }
        return left.peek()==std::char_traits<char>::eof()&&right.peek()==std::char_traits<char>::eof()&&!left.bad()&&!right.bad();
    };
    for(const auto& plugins:legacyPluginDirectories){
        if(plugins.empty())continue;
        const auto legacy=plugins/"Earthworks Planning - Blueprints";
        if(legacy==root)continue;
        if(Redirected(legacy))return fail();
        for(const char* type:{"Sites","Projects"}){
            const auto source=legacy/type,destination=root/type;
            if(Redirected(source))return fail();
            if(!fs::exists(source,ec)){if(ec)return fail();continue;}
            if(!fs::is_directory(source,ec)||ec)return fail();
            for(fs::directory_iterator it(source,ec),end;!ec&&it!=end;it.increment(ec)){
                const auto file=it->path();
                if(file.extension()!=".ewblueprint")continue;
                if(Redirected(file))return fail();
                if(!it->is_regular_file(ec)){if(ec)return fail();continue;}
                bool copied=false;
                for(unsigned suffix=0;suffix<10000;++suffix){
                    auto name=file.filename();
                    if(suffix){name=file.stem();name+=fs::path(" ("+std::to_string(suffix+1)+")");name+=file.extension();}
                    const auto target=destination/name;
                    if(fs::exists(target,ec)||Redirected(target)){
                        if(ec)return fail();
                        if(!Redirected(target)&&fs::is_regular_file(target,ec)&&sameBytes(file,target)){copied=true;break;}
                        if(ec)return fail();
                        continue;
                    }
                    if(ec)return fail();
                    // Stage a complete byte-for-byte copy, then publish without replacement.
                    static std::atomic<unsigned> sequence{0};
                    fs::path temporary;
                    for(unsigned attempt=0;attempt<20;++attempt){
                        temporary=destination/(".ew-migrate-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count())+"-"+std::to_string(sequence++));
                        if(fs::create_directory(temporary,ec))break;
                        temporary.clear();if(ec)return fail();
                    }
                    if(temporary.empty())return fail();
                    struct Cleanup{fs::path p;~Cleanup(){std::error_code ignore;fs::remove(p/"copy.tmp",ignore);fs::remove(p,ignore);}} cleanup{temporary};
                    const auto staged=temporary/"copy.tmp";
                    if(!fs::copy_file(file,staged,fs::copy_options::none,ec)||ec||!sameBytes(file,staged))return fail();
#ifdef _WIN32
                    if(MoveFileW(staged.c_str(),target.c_str())){copied=true;break;}
                    const auto code=GetLastError();if(code!=ERROR_ALREADY_EXISTS&&code!=ERROR_FILE_EXISTS)return fail();
#else
                    if(::link(staged.c_str(),target.c_str())==0){copied=true;break;}
                    if(errno!=EEXIST)return fail();
#endif
                }
                if(!copied)return fail();
            }
            if(ec)return fail();
        }
    }
    if(!fs::create_directory(marker,ec)&&(!fs::is_directory(marker,ec)||ec))return fail();
    return true;
}
bool LibraryFolderLocal(const std::filesystem::path& plugins,const std::filesystem::path& folder){
    if(plugins.empty())return false;
    const auto root=LibraryRoot(plugins);
    if(folder!=root&&folder!=root/"Sites"&&folder!=root/"Projects")return false;
    return !Redirected(root)&&(folder==root||!Redirected(folder));
}
bool LibraryFileLocal(const std::filesystem::path& plugins,const std::filesystem::path& file){
    const auto root=LibraryRoot(plugins);
    const auto parent=file.parent_path();
    return (parent==root/"Sites"||parent==root/"Projects")&&file.extension()==".ewblueprint"&&LibraryFolderLocal(plugins,parent)&&!Redirected(file);
}
bool SaveNew(const std::filesystem::path& plugins,const Blueprint& b,std::filesystem::path& path,std::string& e,localization::Language language){
    path.clear();std::string bytes;if(!Encode(b,bytes,e))return false;
    namespace fs=std::filesystem;std::error_code ec;
    if(plugins.empty())return Fail(e,"Blueprint storage is unavailable.");
    const auto root=LibraryRoot(plugins);
    if(Redirected(root))return Fail(e,"Blueprint root is a redirected directory.");
    for(const char* type:{"Sites","Projects"}){if(Redirected(root/type))return Fail(e,"Blueprint directory is redirected.");fs::create_directories(root/type,ec);if(ec)return Fail(e,"Could not create Blueprint directory.");}
    return PublishNew(root/(b.kind==Kind::Site?"Sites":"Projects"),b.name,bytes,path,e,language);
}
bool Load(const std::filesystem::path& path,Blueprint& b,std::string& e){
    std::error_code ec;const auto size=std::filesystem::file_size(path,ec);if(ec||size>MaxFile)return Fail(e,"Cannot read Blueprint file or file too large.");
    std::ifstream f(path,std::ios::binary);if(!f)return Fail(e,"Cannot open Blueprint file.");
    std::string bytes(static_cast<size_t>(size),'\0');if(!f.read(bytes.data(),static_cast<std::streamsize>(bytes.size()))||f.peek()!=std::char_traits<char>::eof())return Fail(e,"Blueprint file changed or could not be read.");return Decode(bytes,b,e);
}
bool ImportFile(const std::filesystem::path& plugins,const std::filesystem::path& source,std::filesystem::path& saved,std::string& e){
    saved.clear();Blueprint b;if(!Load(source,b,e))return false;return SaveNew(plugins,b,saved,e);
}
bool ExportValue(const Blueprint& b,const std::filesystem::path& folder,std::filesystem::path& saved,std::string& e,localization::Language language){
    saved.clear();std::string bytes;if(!Encode(b,bytes,e))return false;
    return PublishNew(folder,b.name,bytes,saved,e,language);
}
bool ExportFile(const std::filesystem::path& source,const std::filesystem::path& folder,std::filesystem::path& saved,std::string& e){
    saved.clear();Blueprint b;if(!Load(source,b,e))return false;return ExportValue(b,folder,saved,e);
}
bool RenameFile(const std::filesystem::path& plugins,const std::filesystem::path& source,std::string_view name,std::filesystem::path& saved,std::string& e){
    saved.clear();Blueprint b;if(!Load(source,b,e))return false;
    if(b.name==name){saved=source;return true;}
    b.name=name;if(!SaveNew(plugins,b,saved,e))return false;
    std::error_code ec;if(!std::filesystem::remove(source,ec)||ec)return Fail(e,"Renamed copy saved, but old file could not be removed. Both files are retained if present.");
    return true;
}
std::vector<Entry> List(const std::filesystem::path& plugins,std::string& e){
    e.clear();namespace fs=std::filesystem;std::vector<Entry> items;
    if(plugins.empty()){e="Blueprint storage is unavailable.";return items;}
    const auto root=LibraryRoot(plugins);if(Redirected(root)){e="Blueprint root is a redirected directory.";return items;}
    for(const char* type:{"Sites","Projects"}){const auto folder=root/type;std::error_code ec;
        if(Redirected(folder)){e="Blueprint directory is redirected.";continue;}
        if(!fs::exists(folder,ec)){if(ec)e="Cannot access Blueprint directory.";continue;}
        for(fs::directory_iterator it(folder,ec),end;!ec&&it!=end;it.increment(ec)){
            std::error_code status;const auto path=it->path();if(path.extension()!=".ewblueprint"||Redirected(path)||!it->is_regular_file(status)||status)continue;
            Entry entry{};entry.path=path;Load(path,entry.value,entry.error);items.push_back(std::move(entry));
        }if(ec)e="Cannot read Blueprint directory.";
    }std::sort(items.begin(),items.end(),[](const Entry& a,const Entry& b){return a.path<b.path;});return items;
}
} // namespace ew::blueprints
