#include "../TrafficMonitor/TaskbarDisplayProfiles.h"
#include "../TrafficMonitor/DesktopTopology.h"
#include <map>
#include <iostream>
#include <stdexcept>

struct Ini
{
    std::map<std::wstring, std::wstring> values;
    std::wstring GetString(const wchar_t* s, const wchar_t* k, const wchar_t* d) const
    { auto i=values.find(std::wstring(s)+L"/"+k); return i==values.end()?d:i->second; }
    int GetInt(const wchar_t* s,const wchar_t* k,int d) const
    { auto v=GetString(s,k,L""); return v.empty()?d:std::stoi(v); }
    bool GetBool(const wchar_t* s,const wchar_t* k,bool d) const { return GetInt(s,k,d)!=0; }
    void WriteString(const wchar_t* s,const wchar_t* k,const std::wstring& v) { values[std::wstring(s)+L"/"+k]=v; }
    void WriteInt(const wchar_t* s,const wchar_t* k,int v) { WriteString(s,k,std::to_wstring(v)); }
    void WriteBool(const wchar_t* s,const wchar_t* k,bool v) { WriteInt(s,k,v); }
};
int checks=0;
void Check(bool ok) { ++checks; if(!ok) throw std::runtime_error("Check failed: "+std::to_string(checks)); }
int main()
{
    const TaskbarDisplayProfile legacy{3,L"2,1,0",L"CodexQuotaUsage,HardwareSensor"};
    const TaskbarDisplayProfile compact{0,L"1,0,2",L"CodexQuotaUsage"};
    Ini ini;
    TaskbarDisplayProfiles p;
    p.Load(ini,legacy);
    Check(!p.enabled); Check(p.single==legacy); Check(p.multi==legacy); Check(p.active==0);
    auto current=legacy;
    Check(!p.Select(1,current)); Check(current==legacy);
    p.single=compact; p.enabled=true;
    Check(p.Select(1,current)); Check(current==compact); Check(p.active==1);
    Check(!p.Select(0,current)); Check(p.active==1); Check(current==compact);
    Check(!p.Select(1,current));
    current.plugin_display_item=L"CodexQuotaSurplus,unknown-plugin-id";
    const auto edited=current;
    Check(p.Select(2,current)); Check(p.single==edited); Check(current==legacy);
    current.item_order=L"0,2,1";
    const auto multi_edited=current;
    Check(p.Select(1,current)); Check(p.multi==multi_edited); Check(current==edited);
    for(int i=0;i<100;++i) { Check(p.Select(3,current)); Check(current==multi_edited); Check(p.Select(1,current)); Check(current==edited); }
    p.StoreActive(current); p.Save(ini);
    TaskbarDisplayProfiles restored; restored.Load(ini,legacy);
    Check(restored.enabled); Check(restored.active==0); Check(restored.single==edited); Check(restored.multi==multi_edited);
    current=legacy; Check(restored.Select(2,current)); Check(current==multi_edited);
    restored.single=compact; Check(restored.Select(1,current,false,true)); Check(current==compact);
    restored.enabled=false; Check(!restored.Select(2,current)); Check(restored.active==0); Check(current==compact);
    restored.enabled=true; Check(restored.Select(2,current,false,true)); Check(current==multi_edited);
    restored.single={0,L"",L""}; restored.Save(ini);
    p.Load(ini,legacy); Check(p.single.plugin_display_item.empty()); Check(p.single.item_order.empty()); Check(p.single.display_item==0);

    DISPLAYCONFIG_PATH_INFO a{}; a.flags=DISPLAYCONFIG_PATH_ACTIVE; a.sourceInfo.id=0; a.sourceInfo.adapterId.LowPart=12;
    auto clone=a; clone.targetInfo.id=1;
    auto extend=a; extend.sourceInfo.id=1;
    auto other_adapter=a; other_adapter.sourceInfo.adapterId.LowPart=13;
    auto inactive=extend; inactive.flags=0;
    Check(DesktopTopology::CountSources({a})==1);
    Check(DesktopTopology::CountSources({a,clone})==1);
    Check(DesktopTopology::CountSources({a,extend})==2);
    Check(DesktopTopology::CountSources({a,clone,extend})==2);
    Check(DesktopTopology::CountSources({a,other_adapter})==2);
    Check(DesktopTopology::CountSources({a,inactive})==1);
    Check(DesktopTopology::CountSources({})==0);
    DesktopCountDebouncer debounce;
    Check(!debounce.Observe(1,0)); Check(!debounce.Observe(1,999)); Check(debounce.Observe(1,1000));
    Check(!debounce.Observe(2,1001)); Check(!debounce.Observe(1,1500)); Check(!debounce.Observe(1,2000)); Check(debounce.Observe(1,2500));
    Check(!debounce.Observe(0,2600)); Check(!debounce.Observe(1,3000));
    debounce.Reset(); Check(!debounce.Observe(1,5000));
    std::cout<<"PASS "<<checks<<" checks; live desktop count="<<DesktopTopology::CountIndependentDesktops()<<"\n";
}
