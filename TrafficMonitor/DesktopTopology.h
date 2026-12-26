#pragma once
#include <windows.h>
#include <set>
#include <tuple>
#include <vector>

namespace DesktopTopology
{
    inline int CountSources(const std::vector<DISPLAYCONFIG_PATH_INFO>& paths)
    {
        std::set<std::tuple<LONG, DWORD, UINT32>> sources;
        for (const auto& path : paths)
            if ((path.flags & DISPLAYCONFIG_PATH_ACTIVE) != 0)
                sources.emplace(path.sourceInfo.adapterId.HighPart, path.sourceInfo.adapterId.LowPart, path.sourceInfo.id);
        return static_cast<int>(sources.size());
    }

    inline BOOL CALLBACK CollectMonitorRect(HMONITOR, HDC, LPRECT rect, LPARAM context)
    {
        auto& rects = *reinterpret_cast<std::set<std::tuple<LONG, LONG, LONG, LONG>>*>(context);
        rects.emplace(rect->left, rect->top, rect->right, rect->bottom);
        return TRUE;
    }

    inline int CountIndependentDesktops()
    {
        // Clone targets share the same adapter/source pair. A target count would
        // incorrectly classify duplicate mode as multiple independent desktops.
        for (int attempt = 0; attempt < 3; ++attempt)
        {
            UINT32 path_count{}, mode_count{};
            LONG result = GetDisplayConfigBufferSizes(QDC_ONLY_ACTIVE_PATHS, &path_count, &mode_count);
            if (result != ERROR_SUCCESS) break;
            std::vector<DISPLAYCONFIG_PATH_INFO> paths(path_count);
            std::vector<DISPLAYCONFIG_MODE_INFO> modes(mode_count);
            result = QueryDisplayConfig(QDC_ONLY_ACTIVE_PATHS, &path_count, paths.data(), &mode_count, modes.data(), nullptr);
            if (result == ERROR_INSUFFICIENT_BUFFER) continue;
            if (result != ERROR_SUCCESS) break;
            paths.resize(path_count);
            const int count = CountSources(paths);
            if (count > 0) return count;
            break;
        }
        // CCD may be unavailable in an RDP session. Enumerate the session's
        // desktop monitors instead; equal rectangles represent one desktop.
        std::set<std::tuple<LONG, LONG, LONG, LONG>> rects;
        if (!EnumDisplayMonitors(nullptr, nullptr, CollectMonitorRect, reinterpret_cast<LPARAM>(&rects))) return 0;
        return static_cast<int>(rects.size());
    }
}
