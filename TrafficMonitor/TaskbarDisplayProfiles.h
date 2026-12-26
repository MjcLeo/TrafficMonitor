#pragma once
#include <string>
#include <cstdint>

// Only visibility and order belong to a profile. Appearance stays shared.
struct TaskbarDisplayProfile
{
    int display_item{};
    std::wstring item_order;
    std::wstring plugin_display_item;

    bool operator==(const TaskbarDisplayProfile& other) const
    {
        return display_item == other.display_item && item_order == other.item_order
            && plugin_display_item == other.plugin_display_item;
    }
};

class TaskbarDisplayProfiles
{
public:
    bool enabled{};
    TaskbarDisplayProfile single;
    TaskbarDisplayProfile multi;
    // Runtime only: never infer this from the topology saved by a previous run.
    int active{}; // 0: ordinary layout, 1: single desktop, 2: multiple desktops

    template<class Ini> void Load(const Ini& ini, const TaskbarDisplayProfile& legacy)
    {
        enabled = ini.GetBool(L"task_bar", L"auto_switch_display_profile", false);
        LoadProfile(ini, L"task_bar_single_display", single, legacy);
        LoadProfile(ini, L"task_bar_multi_display", multi, legacy);
        active = 0;
    }

    template<class Ini> void Save(Ini& ini) const
    {
        ini.WriteBool(L"task_bar", L"auto_switch_display_profile", enabled);
        SaveProfile(ini, L"task_bar_single_display", single);
        SaveProfile(ini, L"task_bar_multi_display", multi);
    }

    void StoreActive(const TaskbarDisplayProfile& current)
    {
        if (enabled && active == 1) single = current;
        if (enabled && active == 2) multi = current;
    }

    bool Select(int desktop_count, TaskbarDisplayProfile& current, bool store_current = true, bool force = false)
    {
        if (!enabled) { active = 0; return false; }
        if (desktop_count <= 0) return false; // transient topology/query failure
        const int next = desktop_count == 1 ? 1 : 2;
        if (!force && next == active) return false;
        if (store_current) StoreActive(current);
        active = next;
        current = active == 1 ? single : multi;
        return true;
    }

private:
    template<class Ini> static void LoadProfile(const Ini& ini, const wchar_t* section,
        TaskbarDisplayProfile& profile, const TaskbarDisplayProfile& fallback)
    {
        profile.display_item = ini.GetInt(section, L"tbar_display_item", fallback.display_item);
        profile.item_order = ini.GetString(section, L"item_order", fallback.item_order.c_str());
        profile.plugin_display_item = ini.GetString(section, L"plugin_display_item", fallback.plugin_display_item.c_str());
    }
    template<class Ini> static void SaveProfile(Ini& ini, const wchar_t* section, const TaskbarDisplayProfile& profile)
    {
        ini.WriteInt(section, L"tbar_display_item", profile.display_item);
        ini.WriteString(section, L"item_order", profile.item_order);
        ini.WriteString(section, L"plugin_display_item", profile.plugin_display_item);
    }
};

// A topology must remain stable for a second; failed queries cancel the candidate.
class DesktopCountDebouncer
{
public:
    bool Observe(int count, std::uint64_t now)
    {
        if (count <= 0) { Reset(); return false; }
        if (count != m_candidate) { m_candidate = count; m_since = now; return false; }
        return now - m_since >= 1000;
    }
    void Reset() { m_candidate = 0; m_since = 0; }
private:
    int m_candidate{};
    std::uint64_t m_since{};
};
