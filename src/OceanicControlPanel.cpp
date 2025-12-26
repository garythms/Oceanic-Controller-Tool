#include "pch.h"
#include "OceanicControlPanel.h"
#include "NATTrackPlugin.h"
#include <sstream>
#include <iomanip>

COceanicControlPanel::COceanicControlPanel(CNATTrackPlugin* plugin)
    : m_Plugin(plugin)
    , m_IsDragging(false)
    , m_CurrentTab(TAB_CLEARANCES)
{
    // Set default window position and size
    m_WindowArea.left = 100;
    m_WindowArea.top = 100;
    m_WindowArea.right = m_WindowArea.left + 450;  // 450px wide
    m_WindowArea.bottom = m_WindowArea.top + 600;  // 600px tall
}

COceanicControlPanel::~COceanicControlPanel()
{
}

void COceanicControlPanel::OnAsrContentToBeClosed()
{
}

void COceanicControlPanel::OnAsrContentLoaded(bool loaded)
{
}

void COceanicControlPanel::OnRefresh(HDC hDC, int phase)
{
    if (phase != EuroScopePlugIn::REFRESH_PHASE_AFTER_LISTS)
        return;

    DrawWindow(hDC);
}

void COceanicControlPanel::DrawWindow(HDC hDC)
{
    // Draw window background
    HBRUSH bgBrush = CreateSolidBrush(RGB(30, 30, 30));
    FillRect(hDC, &m_WindowArea, bgBrush);
    DeleteObject(bgBrush);
    
    // Draw window border
    HPEN borderPen = CreatePen(PS_SOLID, 2, RGB(100, 100, 100));
    HPEN oldPen = (HPEN)SelectObject(hDC, borderPen);
    HBRUSH oldBrush = (HBRUSH)SelectObject(hDC, GetStockObject(NULL_BRUSH));
    Rectangle(hDC, m_WindowArea.left, m_WindowArea.top, m_WindowArea.right, m_WindowArea.bottom);
    SelectObject(hDC, oldPen);
    SelectObject(hDC, oldBrush);
    DeleteObject(borderPen);
    
    // Draw title bar
    RECT titleBar = m_WindowArea;
    titleBar.bottom = titleBar.top + 30;
    HBRUSH titleBrush = CreateSolidBrush(RGB(50, 50, 50));
    FillRect(hDC, &titleBar, titleBrush);
    DeleteObject(titleBrush);
    
    // Draw title text
    DrawText(hDC, m_WindowArea.left + 10, m_WindowArea.top + 8, "OCEANIC CONTROL PANEL", RGB(255, 255, 255));
    
    // Draw close button
    RECT closeBtn;
    closeBtn.left = m_WindowArea.right - 25;
    closeBtn.top = m_WindowArea.top + 5;
    closeBtn.right = m_WindowArea.right - 5;
    closeBtn.bottom = m_WindowArea.top + 25;
    DrawButton(hDC, closeBtn, "X", RGB(200, 50, 50), OBJECT_CLOSE_BUTTON);
    
    // Make title bar draggable
    AddScreenObject(OBJECT_WINDOW, "", titleBar, false, "");
    
    // Draw tabs
    DrawTabs(hDC);
    
    // Draw active tab content
    switch (m_CurrentTab) {
        case TAB_CLEARANCES:
            DrawClearancesTab(hDC);
            break;
        case TAB_CONFLICTS:
            DrawConflictsTab(hDC);
            break;
        case TAB_ENTRY:
            DrawEntryTab(hDC);
            break;
        case TAB_STATS:
            DrawStatsTab(hDC);
            break;
    }
}

void COceanicControlPanel::DrawTabs(HDC hDC)
{
    int tabWidth = 112;  // 450px / 4 tabs
    int tabHeight = 30;
    int tabY = m_WindowArea.top + 30;
    
    const char* tabNames[] = { "Clearances", "Conflicts", "Entry", "Stats" };
    int tabObjects[] = { OBJECT_TAB_CLEARANCES, OBJECT_TAB_CONFLICTS, OBJECT_TAB_ENTRY, OBJECT_TAB_STATS };
    
    for (int i = 0; i < 4; i++) {
        RECT tabRect;
        tabRect.left = m_WindowArea.left + (i * tabWidth);
        tabRect.top = tabY;
        tabRect.right = tabRect.left + tabWidth;
        tabRect.bottom = tabRect.top + tabHeight;
        
        COLORREF bgColor = (m_CurrentTab == i) ? RGB(70, 70, 70) : RGB(50, 50, 50);
        DrawButton(hDC, tabRect, tabNames[i], bgColor, tabObjects[i]);
    }
}

void COceanicControlPanel::DrawClearancesTab(HDC hDC)
{
    int contentY = m_WindowArea.top + 70;  // Below tabs
    int rowHeight = 35;
    
    // Draw column headers
    DrawText(hDC, m_WindowArea.left + 10, contentY, "CALLSIGN", RGB(200, 200, 200));
    DrawText(hDC, m_WindowArea.left + 90, contentY, "STATUS", RGB(200, 200, 200));
    DrawText(hDC, m_WindowArea.left + 170, contentY, "TRACK", RGB(200, 200, 200));
    DrawText(hDC, m_WindowArea.left + 230, contentY, "FIX", RGB(200, 200, 200));
    DrawText(hDC, m_WindowArea.left + 290, contentY, "FL", RGB(200, 200, 200));
    DrawText(hDC, m_WindowArea.left + 340, contentY, "MACH", RGB(200, 200, 200));
    
    contentY += 25;
    
    // Draw separator line
    HPEN linePen = CreatePen(PS_SOLID, 1, RGB(100, 100, 100));
    HPEN oldPen = (HPEN)SelectObject(hDC, linePen);
    MoveToEx(hDC, m_WindowArea.left + 5, contentY, NULL);
    LineTo(hDC, m_WindowArea.right - 5, contentY);
    SelectObject(hDC, oldPen);
    DeleteObject(linePen);
    
    contentY += 10;
    
    // Get clearances from plugin
    if (!m_Plugin)
        return;
    
    // Access clearances - we need to add a public getter in NATTrackPlugin
    // For now, we'll draw a placeholder
    
    int row = 0;
    int maxRows = 12;  // Fit about 12 rows in the window
    
    // Draw clearance rows (placeholder - will be filled with real data)
    DrawText(hDC, m_WindowArea.left + 10, contentY, "BAW123", RGB(255, 255, 255));
    DrawText(hDC, m_WindowArea.left + 90, contentY, "PENDING", RGB(255, 165, 0));
    DrawText(hDC, m_WindowArea.left + 170, contentY, "A", RGB(255, 255, 255));
    DrawText(hDC, m_WindowArea.left + 230, contentY, "GOMUP", RGB(255, 255, 255));
    DrawText(hDC, m_WindowArea.left + 290, contentY, "370", RGB(255, 255, 255));
    DrawText(hDC, m_WindowArea.left + 340, contentY, "0.85", RGB(255, 255, 255));
    
    // Draw ACK button
    RECT ackBtn;
    ackBtn.left = m_WindowArea.left + 390;
    ackBtn.top = contentY - 5;
    ackBtn.right = ackBtn.left + 50;
    ackBtn.bottom = ackBtn.top + 20;
    DrawButton(hDC, ackBtn, "ACK", RGB(100, 150, 100), OBJECT_ACK_BUTTON_BASE + row);
    
    contentY += rowHeight;
    
    // Show "No clearances" if empty
    if (row == 0) {
        DrawText(hDC, m_WindowArea.left + 150, m_WindowArea.top + 300, "No active clearances", RGB(150, 150, 150));
    }
}

void COceanicControlPanel::DrawConflictsTab(HDC hDC)
{
    int contentY = m_WindowArea.top + 100;
    DrawText(hDC, m_WindowArea.left + 150, contentY, "Conflicts Tab", RGB(255, 255, 255));
    DrawText(hDC, m_WindowArea.left + 100, contentY + 30, "(Coming in next update)", RGB(150, 150, 150));
}

void COceanicControlPanel::DrawEntryTab(HDC hDC)
{
    int contentY = m_WindowArea.top + 100;
    DrawText(hDC, m_WindowArea.left + 170, contentY, "Entry Tab", RGB(255, 255, 255));
    DrawText(hDC, m_WindowArea.left + 100, contentY + 30, "(Coming in next update)", RGB(150, 150, 150));
}

void COceanicControlPanel::DrawStatsTab(HDC hDC)
{
    int contentY = m_WindowArea.top + 100;
    DrawText(hDC, m_WindowArea.left + 170, contentY, "Stats Tab", RGB(255, 255, 255));
    DrawText(hDC, m_WindowArea.left + 100, contentY + 30, "(Coming in next update)", RGB(150, 150, 150));
}

void COceanicControlPanel::DrawButton(HDC hDC, RECT rect, const char* text, COLORREF bgColor, int objectId)
{
    // Draw button background
    HBRUSH btnBrush = CreateSolidBrush(bgColor);
    FillRect(hDC, &rect, btnBrush);
    DeleteObject(btnBrush);
    
    // Draw button border
    HPEN borderPen = CreatePen(PS_SOLID, 1, RGB(80, 80, 80));
    HPEN oldPen = (HPEN)SelectObject(hDC, borderPen);
    HBRUSH oldBrush = (HBRUSH)SelectObject(hDC, GetStockObject(NULL_BRUSH));
    Rectangle(hDC, rect.left, rect.top, rect.right, rect.bottom);
    SelectObject(hDC, oldPen);
    SelectObject(hDC, oldBrush);
    DeleteObject(borderPen);
    
    // Draw button text (centered)
    int textX = rect.left + ((rect.right - rect.left) / 2) - (strlen(text) * 3);
    int textY = rect.top + ((rect.bottom - rect.top) / 2) - 6;
    DrawText(hDC, textX, textY, text, RGB(255, 255, 255));
    
    // Make button clickable
    AddScreenObject(objectId, "", rect, true, "");
}

void COceanicControlPanel::DrawText(HDC hDC, int x, int y, const char* text, COLORREF color)
{
    SetTextColor(hDC, color);
    SetBkMode(hDC, TRANSPARENT);
    
    RECT textRect;
    textRect.left = x;
    textRect.top = y;
    textRect.right = x + 300;
    textRect.bottom = y + 20;
    
    ::DrawText(hDC, text, -1, &textRect, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
}

COLORREF COceanicControlPanel::GetStatusColor(const std::string& status)
{
    if (status == "PENDING") return RGB(255, 165, 0);  // Orange
    if (status == "CLEARED") return RGB(0, 255, 0);    // Green
    return RGB(255, 255, 255);  // White
}

void COceanicControlPanel::OnClickScreenObject(int objectType, const char* objectId, POINT pt, RECT area, int button)
{
    if (button != BUTTON_LEFT)
        return;
    
    // Handle tab clicks
    if (objectType == OBJECT_TAB_CLEARANCES) {
        m_CurrentTab = TAB_CLEARANCES;
    }
    else if (objectType == OBJECT_TAB_CONFLICTS) {
        m_CurrentTab = TAB_CONFLICTS;
    }
    else if (objectType == OBJECT_TAB_ENTRY) {
        m_CurrentTab = TAB_ENTRY;
    }
    else if (objectType == OBJECT_TAB_STATS) {
        m_CurrentTab = TAB_STATS;
    }
    else if (objectType == OBJECT_CLOSE_BUTTON) {
        // Close window - we'll handle this in the plugin
        GetPlugIn()->DisplayUserMessage("OOT", "Panel", "Use .oot panel to reopen", true, false, false, false, false);
    }
    else if (objectType >= OBJECT_ACK_BUTTON_BASE && objectType < OBJECT_OPEN_BUTTON_BASE) {
        // ACK button clicked
        int row = objectType - OBJECT_ACK_BUTTON_BASE;
        // TODO: Acknowledge clearance
        GetPlugIn()->DisplayUserMessage("OOT", "Panel", "ACK clicked", true, false, false, false, false);
    }
    else if (objectType >= OBJECT_OPEN_BUTTON_BASE && objectType < 4000) {
        // OPEN button clicked
        int row = objectType - OBJECT_OPEN_BUTTON_BASE;
        // Open NatTrak
        ShellExecute(NULL, L"open", L"https://nattrak.vatsim.net/controllers/clx/pending", NULL, NULL, SW_SHOWNORMAL);
    }
}

void COceanicControlPanel::OnMoveScreenObject(int objectType, const char* objectId, POINT pt, RECT area, bool released)
{
    if (objectType == OBJECT_WINDOW) {
        if (!released) {
            // Dragging
            if (!m_IsDragging) {
                m_IsDragging = true;
                m_DragOffset.x = pt.x - m_WindowArea.left;
                m_DragOffset.y = pt.y - m_WindowArea.top;
            }
            
            // Move window
            int width = m_WindowArea.right - m_WindowArea.left;
            int height = m_WindowArea.bottom - m_WindowArea.top;
            
            m_WindowArea.left = pt.x - m_DragOffset.x;
            m_WindowArea.top = pt.y - m_DragOffset.y;
            m_WindowArea.right = m_WindowArea.left + width;
            m_WindowArea.bottom = m_WindowArea.top + height;
        }
        else {
            m_IsDragging = false;
        }
    }
}
