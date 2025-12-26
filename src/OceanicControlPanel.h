#pragma once
#include "EuroScopePlugIn.h"
#include <string>
#include <vector>
#include <map>

using namespace EuroScopePlugIn;

// Forward declaration
class CNATTrackPlugin;
struct NATClearance;

class COceanicControlPanel : public CRadarScreen
{
public:
    COceanicControlPanel(CNATTrackPlugin* plugin);
    virtual ~COceanicControlPanel();

    // EuroScope callbacks
    virtual void OnAsrContentToBeClosed();
    virtual void OnAsrContentLoaded(bool loaded);
    virtual void OnRefresh(HDC hDC, int phase);
    virtual void OnClickScreenObject(int objectType, const char* objectId, POINT pt, RECT area, int button);
    virtual void OnMoveScreenObject(int objectType, const char* objectId, POINT pt, RECT area, bool released);

private:
    CNATTrackPlugin* m_Plugin;
    
    // Window properties
    RECT m_WindowArea;
    bool m_IsDragging;
    POINT m_DragOffset;
    
    // Current active tab
    enum Tab {
        TAB_CLEARANCES = 0,
        TAB_CONFLICTS = 1,
        TAB_ENTRY = 2,
        TAB_STATS = 3
    };
    Tab m_CurrentTab;
    
    // Screen object IDs
    static const int OBJECT_WINDOW = 1000;
    static const int OBJECT_TAB_CLEARANCES = 1001;
    static const int OBJECT_TAB_CONFLICTS = 1002;
    static const int OBJECT_TAB_ENTRY = 1003;
    static const int OBJECT_TAB_STATS = 1004;
    static const int OBJECT_CLOSE_BUTTON = 1005;
    static const int OBJECT_ACK_BUTTON_BASE = 2000;  // 2000-2999 for ACK buttons
    static const int OBJECT_OPEN_BUTTON_BASE = 3000; // 3000-3999 for OPEN buttons
    
    // Drawing functions
    void DrawWindow(HDC hDC);
    void DrawTabs(HDC hDC);
    void DrawClearancesTab(HDC hDC);
    void DrawConflictsTab(HDC hDC);
    void DrawEntryTab(HDC hDC);
    void DrawStatsTab(HDC hDC);
    
    // Helper functions
    void DrawButton(HDC hDC, RECT rect, const char* text, COLORREF bgColor, int objectId);
    void DrawText(HDC hDC, int x, int y, const char* text, COLORREF color);
    COLORREF GetStatusColor(const std::string& status);
};
