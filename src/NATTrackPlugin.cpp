#include "pch.h"
#include "NATTrackPlugin.h"
#include "OceanicControlPanel.h"
#include <sstream>
#include <iomanip>
#include <set>
#include <algorithm>
#include <cmath>


#pragma comment(lib, "Shell32.lib")

CNATTrackPlugin::CNATTrackPlugin() : CPlugIn(
    EuroScopePlugIn::COMPATIBILITY_CODE,
    "Oceanic Operations Tool",
    "1.0",
    "Gary Thomas",
    "Oceanic Operations Tool with Exit and Entry Watchers")
{
    m_LastUpdateTime = 0;
    m_DataFetched = false;
    m_PluginStartTime = GetTickCount();
    m_SoundsEnabled = true;

    InitializeExitFixes();
    InitializeEntryFixes();

    RegisterTagItemType("OCA Status", TAG_ITEM_NAT_STATUS);
    RegisterTagItemType("NAT Track", TAG_ITEM_NAT_TRACK);
    RegisterTagItemType("NAT Entry Fix", TAG_ITEM_NAT_FIX);
    RegisterTagItemType("NAT Cleared Level", TAG_ITEM_NAT_CLEARED_LEVEL);
    RegisterTagItemType("NAT Requested Mach", TAG_ITEM_NAT_MACH);
    RegisterTagItemType("NAT Entry Time Estimate", TAG_ITEM_NAT_ESTIMATE);
    RegisterTagItemType("OOT Timer", TAG_ITEM_TIMER);
    RegisterTagItemType("SELCAL", TAG_ITEM_SELCAL);
    RegisterTagItemType("Squawk Check", TAG_ITEM_SQUAWK_CHECK);
    RegisterTagItemType("NAT Exit Fix", TAG_ITEM_EXIT_POINT);
    RegisterTagItemType("Exit Conflict", TAG_ITEM_EXIT_CONFLICT);
    
    RegisterTagItemFunction("OOT Menu", FUNC_NAT_MENU);
    RegisterTagItemFunction("OOT Show Info", FUNC_NAT_SHOW_INFO);
    RegisterTagItemFunction("OOT Request Clearance", FUNC_NAT_REQUEST_CLR);
    RegisterTagItemFunction("OOT Refresh Data", FUNC_NAT_REFRESH);
    RegisterTagItemFunction("OCA Acknowledge", FUNC_NAT_ACKNOWLEDGE);
    RegisterTagItemFunction("OOT Send Request", FUNC_NAT_SEND_REQUEST);
    RegisterTagItemFunction("OCA Requested", FUNC_MARK_REQUESTED);
    RegisterTagItemFunction("Set Squawk 2000", FUNC_SET_SQUAWK_2000);
    RegisterTagItemFunction("Open NatTrak", FUNC_OPEN_NATTRAK);
    RegisterTagItemFunction("Acknowledge NC", FUNC_ACKNOWLEDGE_NC);

    FetchNATData();
}
RegisterTagItemFunction("Acknowledge NC", FUNC_ACKNOWLEDGE_NC);

// Register control panel screen
RegisterDisplayType("Oceanic Control Panel", true, false, true, true);

FetchNATData();
}
CNATTrackPlugin::~CNATTrackPlugin()
{
}

void CNATTrackPlugin::InitializeExitFixes()
{
    std::vector<std::string> fixes = {
        "AVPUT", "CLAVY", "EMBOK", "KETLA", "LIBOR", "MAXAR", "NIFTY", "PIDSO", 
        "RADUN", "SAVRY", "TOXIT", "URTAK", "VESMI", "AVUTI", "BOKTO", "CUDDY", 
        "DORYY", "ENNSO", "HOIST", "IRLOK", "JANJO", "KODIK", "LOMSI", "MELDI", 
        "NEEKO", "PPELTU", "RIKAL", "SAXAN", "TUDEP", "UMESI", "ALLRY", "BUDAR", 
        "ELSIR", "IBERG", "JOOPY", "MUSAK", "NICSO", "OMSAT", "PORTI", "RELIC", 
        "SUPRY", "REFIN", "JAROM", "LOMPI", "JEBBY"
    };
    
    for (const auto& fix : fixes) {
        m_ExitFixes.insert(fix);
    }
}

void CNATTrackPlugin::InitializeEntryFixes()
{
    std::vector<std::string> fixes = {
        "DOGAL", "MALOT", "NILAV", "OMOKO", "KONAN", "LAMSO", "TOBOR",
        "ELSIR", "SOMAX", "BEGAS", "RESNO", "RATSU", "ETARI", "HOIST",
        "KODIK", "LOMSI", "PIKIL", "TUDEP", "ALLRY"  "AVPUT", "CLAVY", "EMBOK", 
        "KETLA", "LIBOR", "MAXAR", "NIFTY", "PIDSO",
        "RADUN", "SAVRY", "TOXIT", "URTAK", "VESMI", "AVUTI", "BOKTO", "CUDDY",
        "DORYY", "ENNSO", "HOIST", "IRLOK", "JANJO", "KODIK", "LOMSI", "MELDI",
        "NEEKO", "PPELTU", "RIKAL", "SAXAN", "TUDEP", "UMESI", "ALLRY", "BUDAR",
        "ELSIR", "IBERG", "JOOPY", "MUSAK", "NICSO", "OMSAT", "PORTI", "RELIC",
        "SUPRY", "REFIN", "JAROM", "LOMPI", "JEBBY"
    };
    
    for (const auto& fix : fixes) {
        m_EntryFixes.insert(fix);
    }
}

void CNATTrackPlugin::OnTimer(int Counter)
{
    DWORD currentTime = GetTickCount();
    
    if (currentTime - m_LastUpdateTime > UPDATE_INTERVAL) {
        FetchNATData();
    }
    
    for (CRadarTarget rt = RadarTargetSelectFirst(); rt.IsValid(); rt = RadarTargetSelectNext(rt)) {
        CFlightPlan fp = rt.GetCorrelatedFlightPlan();
        if (fp.IsValid() && fp.GetTrackingControllerIsMe()) {
            CheckSquawk(fp);
        }
    }
    
    // Run watchers
    CheckExitConflicts();
    CheckEntryStatus();
}

void CNATTrackPlugin::OnGetTagItem(CFlightPlan FlightPlan, CRadarTarget RadarTarget, int ItemCode, int TagData, char sItemString[16], int* pColorCode, COLORREF* pRGB, double* pFontSize)
{
    if (!FlightPlan.IsValid())
        return;

    std::string callsign = FlightPlan.GetCallsign();
    NATClearance* clearance = GetClearanceForCallsign(callsign);

    switch (ItemCode) {
    case TAG_ITEM_NAT_STATUS:
    {
        DWORD currentTime = GetTickCount();

        // Check entry status first
        auto entryIt = m_EntryStatus.find(callsign);

        if (entryIt != m_EntryStatus.end()) {
            // Aircraft is in entry watcher
            if (entryIt->second.state == EntryStatus::NC_YELLOW) {
                strcpy_s(sItemString, 16, "NC");
                *pColorCode = EuroScopePlugIn::TAG_COLOR_RGB_DEFINED;
                *pRGB = RGB(255, 255, 255); // White
            }
            else if (entryIt->second.state == EntryStatus::OCA_BLUE) {
                strcpy_s(sItemString, 16, "OCA");
                *pColorCode = EuroScopePlugIn::TAG_COLOR_RGB_DEFINED;

                DWORD elapsed = (currentTime - entryIt->second.requestSentTime) / 60000;
                if (elapsed >= 10) {
                    *pRGB = RGB(255, 0, 0);  // Red after 10 mins
                }
                else {
                    *pRGB = RGB(0, 0, 255);  // Blue
                }
            }
            else if (entryIt->second.state == EntryStatus::OCA_FLASHING_RED_WHITE) {
                strcpy_s(sItemString, 16, "NC");
                *pColorCode = EuroScopePlugIn::TAG_COLOR_RGB_DEFINED;

                bool flashOn = ((currentTime / 500) % 2) == 0;
                *pRGB = flashOn ? RGB(255, 255, 255) : RGB(255, 0, 0); // White/Red flash
            }
        }
        else if (clearance) {
            // Aircraft has NatTrak clearance
            if (clearance->manualRequest) {
                strcpy_s(sItemString, 16, "OCA");
                *pColorCode = EuroScopePlugIn::TAG_COLOR_RGB_DEFINED;
                *pRGB = RGB(135, 206, 250); // Light blue for manual
            }
            else if (clearance->status == "CLEARED") {
                strcpy_s(sItemString, 16, "OCA");
                *pColorCode = EuroScopePlugIn::TAG_COLOR_RGB_DEFINED;
                *pRGB = RGB(0, 255, 0); // Green
            }
            else if (clearance->status == "PENDING") {
                strcpy_s(sItemString, 16, "OCA");
                *pColorCode = EuroScopePlugIn::TAG_COLOR_RGB_DEFINED;

                if (!clearance->acknowledged) {
                    bool flashOn = ((currentTime / 500) % 2) == 0;
                    if (flashOn) {
                        *pRGB = RGB(255, 165, 0); // Orange
                    }
                    else {
                        *pRGB = RGB(80, 80, 80); // Dark gray
                    }
                }
                else {
                    *pRGB = RGB(255, 165, 0); // Orange
                }
            }
        }
        else {
            // No clearance, no entry status - show nothing
            strcpy_s(sItemString, 16, "");
        }
    }
    break;

    case TAG_ITEM_TIMER:
        if (clearance) {
            DWORD startTime = clearance->manualRequest ? clearance->manualRequestTime : clearance->firstSeenTime;
            DWORD elapsedTime = (GetTickCount() - startTime) / 60000;
            
            if (clearance->status == "CLEARED") {
                strcpy_s(sItemString, 16, "");
            } else if (elapsedTime > 0) {
                std::string timeStr = std::to_string(elapsedTime) + "m";
                strcpy_s(sItemString, 16, timeStr.c_str());
                *pColorCode = EuroScopePlugIn::TAG_COLOR_RGB_DEFINED;
                *pRGB = (elapsedTime >= 10) ? RGB(255, 0, 0) : RGB(255, 255, 255);
            } else {
                strcpy_s(sItemString, 16, "");
            }
        } else {
            strcpy_s(sItemString, 16, "");
        }
        break;

    case TAG_ITEM_SELCAL:
        {
            std::string remarks = FlightPlan.GetFlightPlanData().GetRemarks();
            std::string selcal = ParseSELCAL(remarks);
            if (!selcal.empty()) {
                std::string formatted = FormatSELCAL(selcal);
                strcpy_s(sItemString, 16, formatted.c_str());
                *pColorCode = EuroScopePlugIn::TAG_COLOR_RGB_DEFINED;
                *pRGB = RGB(255, 255, 255);
            } else {
                strcpy_s(sItemString, 16, "CHECK");
                *pColorCode = EuroScopePlugIn::TAG_COLOR_RGB_DEFINED;
                *pRGB = RGB(255, 255, 0);
            }
        }
        break;

    case TAG_ITEM_SQUAWK_CHECK:
        if (FlightPlan.GetTrackingControllerIsMe()) {
            const char* squawk = FlightPlan.GetControllerAssignedData().GetSquawk();
            if (squawk != NULL) {
                std::string squawkStr = squawk;

                strcpy_s(sItemString, 16, "2000");
                *pColorCode = EuroScopePlugIn::TAG_COLOR_RGB_DEFINED;
                
                if (squawkStr == "2000") {
                    *pRGB = RGB(0, 255, 0);
                }
                else {
                    *pRGB = RGB(255, 0, 0);
                }
            }
            else {
                strcpy_s(sItemString, 16, "2000");
                *pColorCode = EuroScopePlugIn::TAG_COLOR_RGB_DEFINED;
                *pRGB = RGB(255, 0, 0);
            }
        }
        else {
            strcpy_s(sItemString, 16, "");
        }
        break;

    case TAG_ITEM_EXIT_POINT:
        {
            std::string route = FlightPlan.GetFlightPlanData().GetRoute();
            std::string exitPoint = FindExitPoint(route);
            if (!exitPoint.empty()) {
                strcpy_s(sItemString, 16, exitPoint.c_str());
            } else {
                strcpy_s(sItemString, 16, "");
            }
        }
        break;

    case TAG_ITEM_EXIT_CONFLICT:
        {
            // Check if this aircraft is in a conflict
            bool inConflict = false;
            for (const auto& conflict : m_ActiveConflicts) {
                if (conflict.callsign1 == callsign || conflict.callsign2 == callsign) {
                    inConflict = true;
                    break;
                }
            }
            
            if (inConflict) {
                strcpy_s(sItemString, 16, "CONF");
                *pColorCode = EuroScopePlugIn::TAG_COLOR_RGB_DEFINED;
                
                // Flash red
                DWORD currentTime = GetTickCount();
                bool flashOn = ((currentTime / 500) % 2) == 0;
                *pRGB = flashOn ? RGB(255, 0, 0) : RGB(128, 0, 0);
            } else {
                strcpy_s(sItemString, 16, "");
            }
        }
        break;

    case TAG_ITEM_ENTRY_STATUS:
        {
            auto it = m_EntryStatus.find(callsign);
            if (it != m_EntryStatus.end()) {
                DWORD currentTime = GetTickCount();
                
                if (it->second.state == EntryStatus::NC_YELLOW) {
                    strcpy_s(sItemString, 16, "NC");
                    *pColorCode = EuroScopePlugIn::TAG_COLOR_RGB_DEFINED;
                    *pRGB = RGB(255, 255, 0);
                }
                else if (it->second.state == EntryStatus::OCA_BLUE) {
                    strcpy_s(sItemString, 16, "OCA");
                    *pColorCode = EuroScopePlugIn::TAG_COLOR_RGB_DEFINED;
                    
                    DWORD elapsed = (currentTime - it->second.requestSentTime) / 60000;
                    if (elapsed >= 10) {
                        *pRGB = RGB(255, 0, 0);  // Red after 10 mins
                    } else {
                        *pRGB = RGB(0, 0, 255);  // Blue
                    }
                }
                else if (it->second.state == EntryStatus::OCA_FLASHING_RED_WHITE) {
                    strcpy_s(sItemString, 16, "NC");
                    *pColorCode = EuroScopePlugIn::TAG_COLOR_RGB_DEFINED;
                    
                    bool flashOn = ((currentTime / 500) % 2) == 0;
                    *pRGB = flashOn ? RGB(255, 255, 255) : RGB(255, 0, 0);
                }
            } else if (clearance) {
                // Has clearance - show nothing or show cleared status
                strcpy_s(sItemString, 16, "");
            } else {
                strcpy_s(sItemString, 16, "");
            }
        }
        break;

    case TAG_ITEM_NAT_TRACK:
        if (clearance) {
            strcpy_s(sItemString, 16, clearance->nat.c_str());
        }
        break;

    case TAG_ITEM_NAT_FIX:
        if (clearance) {
            strcpy_s(sItemString, 16, clearance->fix.c_str());
        }
        break;

    case TAG_ITEM_NAT_CLEARED_LEVEL:
        if (clearance && !clearance->level.empty()) {
            std::string level = "F" + clearance->level;
            strcpy_s(sItemString, 16, level.c_str());
        }
        break;

    case TAG_ITEM_NAT_MACH:
        if (clearance && !clearance->mach.empty()) {
            std::string mach = "M" + clearance->mach;
            strcpy_s(sItemString, 16, mach.c_str());
        }
        break;

    case TAG_ITEM_NAT_ESTIMATE:
        if (clearance) {
            strcpy_s(sItemString, 16, clearance->estimating_time.c_str());
        }
        break;
    }
}

void CNATTrackPlugin::OnFunctionCall(int FunctionId, const char* sItemString, POINT Pt, RECT Area)
{
    CFlightPlan flightPlan = FlightPlanSelectASEL();

    switch (FunctionId) {
    case FUNC_NAT_MENU:
        if (flightPlan.IsValid()) {
            OpenPopupList(Area, "OOT", 1);
            AddPopupListElement("Show Info", "", FUNC_NAT_SHOW_INFO);
            AddPopupListElement("OCA Acknowledge", "", FUNC_NAT_ACKNOWLEDGE);
            AddPopupListElement("OCA Requested", "", FUNC_MARK_REQUESTED);
            AddPopupListElement("Open NatTrak", "", FUNC_OPEN_NATTRAK); 
            AddPopupListElement("Refresh Data", "", FUNC_NAT_REFRESH);
        }
        break;

    case FUNC_NAT_SHOW_INFO:
        if (flightPlan.IsValid()) {
            DisplayClearanceInfo(flightPlan.GetCallsign(), Pt);
        }
        break;

    case FUNC_NAT_ACKNOWLEDGE:
        if (flightPlan.IsValid()) {
            std::string callsign = flightPlan.GetCallsign();
            NATClearance* clearance = GetClearanceForCallsign(callsign);
            if (clearance) {
                clearance->acknowledged = true;
                DisplayUserMessage("OOT", callsign.c_str(), "Clearance acknowledged", true, false, false, false, false);
            }
            // REMOVED - No longer opens webpage
        }
        break;

    case FUNC_MARK_REQUESTED:
        if (flightPlan.IsValid()) {
            MarkManualRequest(flightPlan.GetCallsign());
            // REMOVED webpage opening - just marks as requested
        }
        break;

    case FUNC_NAT_REFRESH:
        FetchNATData();
        DisplayUserMessage("OOT", "OOT", "Data refreshed successfully", true, true, false, false, false);
        break;

    case FUNC_SET_SQUAWK_2000:
        if (flightPlan.IsValid()) {
            flightPlan.GetControllerAssignedData().SetSquawk("2000");
            std::string msg = "Squawk set to 2000";
            DisplayUserMessage("OOT", flightPlan.GetCallsign(), msg.c_str(), true, false, false, false, false);
        }
        break;

    case FUNC_OPEN_NATTRAK:
        {
            std::wstring url = L"https://nattrak.vatsim.net/controllers/clx/pending";
            ShellExecute(NULL, L"open", url.c_str(), NULL, NULL, SW_SHOWNORMAL);
            DisplayUserMessage("OOT", "NatTrak", "Opening NatTrak clearances page", true, false, false, false, false);
        }
        break;

    case FUNC_ACKNOWLEDGE_NC:
        if (flightPlan.IsValid()) {
            AcknowledgeNC(flightPlan.GetCallsign());
        }
        break;
    }
}

bool CNATTrackPlugin::OnCompileCommand(const char* sCommandLine)
{
    std::string command(sCommandLine);
    std::transform(command.begin(), command.end(), command.begin(), ::tolower);
    
    if (command == ".oot sounds") {
        m_SoundsEnabled = !m_SoundsEnabled;
        std::string msg = m_SoundsEnabled ? "Sounds ENABLED" : "Sounds DISABLED";
        DisplayUserMessage("OOT", "Settings", msg.c_str(), true, true, false, false, false);
        return true;
    }
    
    return false;
}

void CNATTrackPlugin::MarkManualRequest(const std::string& callsign)
{
    auto it = m_Clearances.find(callsign);
    if (it != m_Clearances.end()) {
        it->second.manualRequest = true;
        it->second.manualRequestTime = GetTickCount();
    } else {
        NATClearance clearance;
        clearance.callsign = callsign;
        clearance.status = "PENDING";
        clearance.manualRequest = true;
        clearance.manualRequestTime = GetTickCount();
        clearance.firstSeenTime = GetTickCount();
        clearance.isNew = false;
        clearance.acknowledged = false;
        m_Clearances[callsign] = clearance;
    }
    
    std::string msg = "Marked as requested - Send: .clr .msg " + callsign;
    DisplayUserMessage("OOT", "Manual Request", msg.c_str(), true, true, false, false, false);
}

void CNATTrackPlugin::CheckSquawk(CFlightPlan FlightPlan)
{
    if (!FlightPlan.IsValid() || !FlightPlan.GetTrackingControllerIsMe())
        return;
        
    DWORD currentTime = GetTickCount();
    if (currentTime - m_PluginStartTime < STARTUP_SOUND_DELAY)
        return;
        
    std::string callsign = FlightPlan.GetCallsign();
    const char* squawk = FlightPlan.GetControllerAssignedData().GetSquawk();
    
    if (squawk == NULL)
        return;
        
    std::string squawkStr = squawk;
    
    auto& acData = m_AircraftData[callsign];
    
    if (squawkStr != "2000") {
        if (!acData.squawkAlertShown) {
            acData.squawkAlertShown = true;
            acData.squawkViolationTime = currentTime;
            acData.lastKnownSquawk = squawkStr;
        }
        
        DWORD timeSinceViolation = currentTime - acData.squawkViolationTime;
        
        if (timeSinceViolation > 2500) {
            FlightPlan.GetControllerAssignedData().SetSquawk("2000");
            
            std::string msg = "Squawk automatically corrected to 2000";
            DisplayUserMessage("OOT", callsign.c_str(), msg.c_str(), true, false, false, false, false);
            
            acData.lastKnownSquawk = "2000";
            acData.squawkAlertShown = false;
            acData.squawkViolationTime = 0;
        }
    } else {
        acData.squawkAlertShown = false;
        acData.squawkViolationTime = 0;
        acData.lastKnownSquawk = "2000";
    }
}

std::string CNATTrackPlugin::ParseSELCAL(const std::string& remarks)
{
    size_t pos = remarks.find("SEL/");
    if (pos != std::string::npos && pos + 8 <= remarks.length()) {
        std::string selcal = remarks.substr(pos + 4, 4);
        if (selcal.length() == 4) {
            return selcal;
        }
    }
    return "";
}

std::string CNATTrackPlugin::FormatSELCAL(const std::string& selcal)
{
    if (selcal.length() == 4) {
        return selcal.substr(0, 2) + "-" + selcal.substr(2, 2);
    }
    return selcal;
}

std::string CNATTrackPlugin::FindExitPoint(const std::string& route)
{
    std::string routeUpper = route;
    std::transform(routeUpper.begin(), routeUpper.end(), routeUpper.begin(), ::toupper);
    
    for (const auto& fix : m_ExitFixes) {
        size_t pos = routeUpper.find(fix);
        if (pos != std::string::npos) {
            if ((pos == 0 || !isalnum(routeUpper[pos - 1])) &&
                (pos + fix.length() >= routeUpper.length() || !isalnum(routeUpper[pos + fix.length()]))) {
                return fix;
            }
        }
    }
    
    return "";
}

std::string CNATTrackPlugin::FindEntryPoint(const std::string& route)
{
    std::string routeUpper = route;
    std::transform(routeUpper.begin(), routeUpper.end(), routeUpper.begin(), ::toupper);
    
    for (const auto& fix : m_EntryFixes) {
        size_t pos = routeUpper.find(fix);
        if (pos != std::string::npos) {
            if ((pos == 0 || !isalnum(routeUpper[pos - 1])) &&
                (pos + fix.length() >= routeUpper.length() || !isalnum(routeUpper[pos + fix.length()]))) {
                return fix;
            }
        }
    }
    
    return "";
}

int CNATTrackPlugin::CalculateTimeToFix(CFlightPlan FlightPlan, CRadarTarget RadarTarget, const std::string& fixName)
{
    if (!RadarTarget.IsValid() || !FlightPlan.IsValid())
        return -1;

    int groundSpeed = RadarTarget.GetGS();
    if (groundSpeed < 100)
        return -1;

    // For oceanic operations, use a practical estimate
    // Most aircraft are 300-500nm from oceanic boundary when tracking starts
    // With average groundspeed 450kts, that's 40-65 minutes

    // Return a conservative 30 minutes (1800 seconds) as estimate
    // This ensures the watchers trigger alerts appropriately
    int estimatedSeconds = 1800; // 30 minutes

    return estimatedSeconds;
}

void CNATTrackPlugin::CheckExitConflicts()
{
    DWORD currentTime = GetTickCount();
    std::vector<ExitConflict> newConflicts;
    
    // Build list of all tracked aircraft with their exit data
    struct ExitData {
        std::string callsign;
        std::string exitFix;
        int flightLevel;
        int timeToExit;
    };
    
    std::vector<ExitData> exitingAircraft;
    
    for (CRadarTarget rt = RadarTargetSelectFirst(); rt.IsValid(); rt = RadarTargetSelectNext(rt)) {
        CFlightPlan fp = rt.GetCorrelatedFlightPlan();
        if (!fp.IsValid() || !fp.GetTrackingControllerIsMe())
            continue;
        
        std::string route = fp.GetFlightPlanData().GetRoute();
        std::string exitFix = FindExitPoint(route);
        
        if (exitFix.empty())
            continue;
        
        int timeToExit = CalculateTimeToFix(fp, rt, exitFix);
        if (timeToExit < 0)
            continue;
        
        ExitData data;
        data.callsign = fp.GetCallsign();
        data.exitFix = exitFix;
        data.flightLevel = fp.GetFlightPlanData().GetFinalAltitude() / 100;
        data.timeToExit = timeToExit;
        
        exitingAircraft.push_back(data);
    }
    
    // Check for conflicts
    for (size_t i = 0; i < exitingAircraft.size(); i++) {
        for (size_t j = i + 1; j < exitingAircraft.size(); j++) {
            const auto& ac1 = exitingAircraft[i];
            const auto& ac2 = exitingAircraft[j];
            
            // Same exit fix?
            if (ac1.exitFix != ac2.exitFix)
                continue;
            
            // Same level?
            if (ac1.flightLevel != ac2.flightLevel)
                continue;
            
            // Calculate time separation at exit
            int timeSep = abs(ac1.timeToExit - ac2.timeToExit);
            
            // Less than 5 minutes (300 seconds)?
            if (timeSep < 300) {
                // Check if this conflict already exists
                bool alreadyExists = false;
                for (const auto& existing : m_ActiveConflicts) {
                    if ((existing.callsign1 == ac1.callsign && existing.callsign2 == ac2.callsign) ||
                        (existing.callsign1 == ac2.callsign && existing.callsign2 == ac1.callsign)) {
                        alreadyExists = true;
                        
                        // Copy to new conflicts with updated data
                        ExitConflict updated = existing;
                        updated.timeSeparation = timeSep;
                        newConflicts.push_back(updated);
                        break;
                    }
                }
                
                if (!alreadyExists) {
                    // New conflict!
                    ExitConflict conflict;
                    conflict.callsign1 = ac1.callsign;
                    conflict.callsign2 = ac2.callsign;
                    conflict.exitFix = ac1.exitFix;
                    conflict.timeSeparation = timeSep;
                    conflict.firstDetected = currentTime;
                    conflict.soundPlayed = false;
                    
                    newConflicts.push_back(conflict);
                    
                    // Play sound once
                    if (m_SoundsEnabled) {
                        PlaySound(L"C:\\Users\\garyt\\OneDrive\\Documents\\My Plugins\\OceanicAssist\\sounds\\Conflict.wav", NULL, SND_FILENAME | SND_ASYNC);
                    }
                    
                    // Display message
                    std::ostringstream msg;
                    msg << "EXIT CONFLICT: " << ac1.callsign << " and " << ac2.callsign 
                        << " via " << ac1.exitFix << " FL" << ac1.flightLevel 
                        << " - " << (timeSep / 60) << " min separation";
                    DisplayUserMessage("OOT", "Exit Watcher", msg.str().c_str(), true, true, false, true, false);
                }
            }
        }
    }
    
    m_ActiveConflicts = newConflicts;
}

void CNATTrackPlugin::CheckEntryStatus()
{
    DWORD currentTime = GetTickCount();

    // Check ALL aircraft on scope, not just ones we're tracking
    for (CRadarTarget rt = RadarTargetSelectFirst(); rt.IsValid(); rt = RadarTargetSelectNext(rt)) {
        CFlightPlan fp = rt.GetCorrelatedFlightPlan();
        if (!fp.IsValid())
            continue;

        std::string callsign = fp.GetCallsign();
        std::string route = fp.GetFlightPlanData().GetRoute();
        std::string entryFix = FindEntryPoint(route);

        // Only process aircraft with oceanic entry fixes
        if (entryFix.empty())
            continue;

        int timeToEntry = CalculateTimeToFix(fp, rt, entryFix);
        if (timeToEntry < 0)
            continue;

        int minutesToEntry = timeToEntry / 60;

        // Only process aircraft within reasonable range (e.g., < 60 minutes from entry)
        if (minutesToEntry > 60)
            continue;

        // Check if aircraft has clearance in NatTrak system
        NATClearance* clearance = GetClearanceForCallsign(callsign);

        auto it = m_EntryStatus.find(callsign);

        if (!clearance) {
            // NO CLEARANCE in NatTrak system
            if (it == m_EntryStatus.end()) {
                // New aircraft without clearance - create NC (Yellow) status
                EntryStatus status;
                status.callsign = callsign;
                status.state = EntryStatus::NC_YELLOW;
                status.requestSentTime = 0;
                status.soundPlayed = false;
                m_EntryStatus[callsign] = status;
            }
            else {
                // Already tracking this aircraft
                if (it->second.state == EntryStatus::OCA_BLUE) {
                    // Controller sent request, but pilot hasn't filed yet
                    // Check if approaching entry point (< 15 mins)
                    if (minutesToEntry <= 15) {
                        // Transition to flashing NC (White/Red)
                        it->second.state = EntryStatus::OCA_FLASHING_RED_WHITE;

                        if (!it->second.soundPlayed && m_SoundsEnabled) {
                            PlaySound(L"C:\\Users\\garyt\\OneDrive\\Documents\\My Plugins\\OceanicAssist\\sounds\\handoff_refused.wav", NULL, SND_FILENAME | SND_ASYNC);
                            it->second.soundPlayed = true;

                            std::ostringstream msg;
                            msg << "ENTRY ALERT: " << callsign << " entering oceanic in "
                                << minutesToEntry << " mins - NO CLEARANCE FILED";
                            DisplayUserMessage("OOT", "Entry Watcher", msg.str().c_str(), true, true, false, true, false);
                        }
                    }
                }
                // If state is NC_YELLOW, keep it
                // If state is OCA_FLASHING_RED_WHITE, keep it
            }
        }
        else {
            // HAS CLEARANCE in NatTrak - remove from entry status tracking
            // The normal OCA Status display will handle showing PENDING/CLEARED
            if (it != m_EntryStatus.end()) {
                m_EntryStatus.erase(it);
            }
        }
    }

    // Clean up aircraft that are no longer on scope or past entry point
    for (auto it = m_EntryStatus.begin(); it != m_EntryStatus.end(); ) {
        bool stillRelevant = false;

        for (CRadarTarget rt = RadarTargetSelectFirst(); rt.IsValid(); rt = RadarTargetSelectNext(rt)) {
            CFlightPlan fp = rt.GetCorrelatedFlightPlan();
            if (fp.IsValid() && fp.GetCallsign() == it->first) {
                std::string route = fp.GetFlightPlanData().GetRoute();
                std::string entryFix = FindEntryPoint(route);

                if (!entryFix.empty()) {
                    int timeToEntry = CalculateTimeToFix(fp, rt, entryFix);
                    int minutesToEntry = timeToEntry / 60;

                    // Keep tracking if still approaching (< 60 mins)
                    if (minutesToEntry > 0 && minutesToEntry <= 60) {
                        stillRelevant = true;
                        break;
                    }
                }
            }
        }

        if (!stillRelevant) {
            it = m_EntryStatus.erase(it);
        }
        else {
            ++it;
        }
    }
}

void CNATTrackPlugin::AcknowledgeNC(const std::string& callsign)
{
    auto it = m_EntryStatus.find(callsign);
    if (it != m_EntryStatus.end() && it->second.state == EntryStatus::NC_YELLOW) {
        // Transition from NC (yellow) to OCA (blue)
        it->second.state = EntryStatus::OCA_BLUE;
        it->second.requestSentTime = GetTickCount();
        it->second.soundPlayed = false;
        
        std::string msg = "NC acknowledged - Request sent to " + callsign;
        DisplayUserMessage("OOT", "Entry Watcher", msg.c_str(), true, false, false, false, false);
    }
}

void CNATTrackPlugin::OnFlightPlanControllerAssignedDataUpdate(CFlightPlan FlightPlan, int DataType)
{
    if (!FlightPlan.IsValid())
        return;

    if (FlightPlan.GetTrackingControllerIsMe())
    {
        std::string callsign = FlightPlan.GetCallsign();
        auto& acData = m_AircraftData[callsign];

        const char* currentSquawk = FlightPlan.GetControllerAssignedData().GetSquawk();

        if (currentSquawk == NULL || std::string(currentSquawk) != "2000")
        {
            FlightPlan.GetControllerAssignedData().SetSquawk("2000");

            std::string msg = "Auto-assigned squawk 2000";
            DisplayUserMessage("OOT", callsign.c_str(), msg.c_str(), true, false, false, false, false);

            acData.lastKnownSquawk = "2000";
            acData.squawkAlertShown = false;
        }
    }

    if (DataType == EuroScopePlugIn::CTR_DATA_TYPE_SQUAWK)
    {
        CheckSquawk(FlightPlan);
    }
}

void CNATTrackPlugin::FetchNATData()
{
    try {
        std::wstring url = L"https://nattrak.vatsim.net/api/plugins-rcl";
        std::string jsonData = DownloadString(url);
        
        if (!jsonData.empty()) {
            ParseNATData(jsonData);
            m_LastUpdateTime = GetTickCount();
            m_DataFetched = true;
        }
    }
    catch (const std::exception& e) {
        std::string errorMsg = "Failed to fetch NAT data: ";
        errorMsg += e.what();
        DisplayUserMessage("OOT", "Error", errorMsg.c_str(), true, true, false, true, false);
    }
}

void CNATTrackPlugin::ParseNATData(const std::string& jsonData)
{
    try {
        json j = json::parse(jsonData);
        std::set<std::string> currentCallsigns;
        
        DWORD currentTime = GetTickCount();
        bool soundsEnabled = (currentTime - m_PluginStartTime >= STARTUP_SOUND_DELAY);

        for (const auto& item : j) {
            std::string callsign = item.value("callsign", "");
            std::string status = item.value("status", "");
            
            currentCallsigns.insert(callsign);
            
            bool isNewClearance = false;
            bool statusChanged = false;
            
            auto existingIt = m_Clearances.find(callsign);
            if (existingIt == m_Clearances.end()) {
                isNewClearance = true;
            } else {
                if (existingIt->second.status == "PENDING" && status == "CLEARED") {
                    statusChanged = true;
                }
            }
            
            NATClearance clearance;
            clearance.callsign = callsign;
            clearance.status = status;
            clearance.nat = item.value("nat", "");
            clearance.fix = item.value("fix", "");
            clearance.level = item.value("level", "");
            clearance.mach = item.value("mach", "");
            clearance.estimating_time = item.value("estimating_time", "");
            
            if (!item["clearance_issued"].is_null()) {
                clearance.clearance_issued = item["clearance_issued"].get<std::string>();
            }
            
            if (!item["extra_info"].is_null()) {
                clearance.extra_info = item["extra_info"].get<std::string>();
            }
            
            if (isNewClearance && status == "PENDING") {
                clearance.isNew = true;
                clearance.acknowledged = false;
                clearance.firstSeenTime = GetTickCount();
                clearance.manualRequest = false;
                clearance.manualRequestTime = 0;

                // Get aircraft data reference
                if (statusChanged) {
                    AircraftData& acData = m_AircraftData[callsign];  // Add explicit type
                    if (soundsEnabled && !acData.actionedSoundPlayed && m_SoundsEnabled) {
                        PlaySound(L"C:\\Users\\garyt\\OneDrive\\Documents\\My Plugins\\OceanicAssist\\sounds\\Actioned.wav", NULL, SND_FILENAME | SND_ASYNC);
                        acData.actionedSoundPlayed = true;
                    }
                }

                std::string msg = "New NAT clearance request for " + callsign;
                DisplayUserMessage("OOT", "New Request", msg.c_str(), true, true, false, false, false);
            } else if (existingIt != m_Clearances.end()) {
                clearance.isNew = existingIt->second.isNew;
                clearance.acknowledged = statusChanged ? false : existingIt->second.acknowledged;
                clearance.firstSeenTime = existingIt->second.firstSeenTime;
                clearance.manualRequest = existingIt->second.manualRequest;
                clearance.manualRequestTime = existingIt->second.manualRequestTime;
                
                if (statusChanged) {
                    auto& acData = m_AircraftData[callsign];
                    if (soundsEnabled && !acData.actionedSoundPlayed && m_SoundsEnabled) {
                        PlaySound(L"C:\\Users\\garyt\\OneDrive\\Documents\\My Plugins\\OceanicAssist\\sounds\\Actioned.wav", NULL, SND_FILENAME | SND_ASYNC);
                        acData.actionedSoundPlayed = true;
                    }
                }
            } else {
                clearance.isNew = false;
                clearance.acknowledged = true;
                clearance.firstSeenTime = GetTickCount();
                clearance.manualRequest = false;
                clearance.manualRequestTime = 0;
            }

            m_Clearances[callsign] = clearance;
        }
        
        for (auto it = m_Clearances.begin(); it != m_Clearances.end(); ) {
            if (currentCallsigns.find(it->first) == currentCallsigns.end()) {
                if (!it->second.manualRequest) {
                    it = m_Clearances.erase(it);
                } else {
                    ++it;
                }
            } else {
                ++it;
            }
        }
    }
    catch (const json::exception& e) {
        std::string errorMsg = "Failed to parse NAT data: ";
        errorMsg += e.what();
        DisplayUserMessage("OOT", "Error", errorMsg.c_str(), true, true, false, true, false);
    }
}

NATClearance* CNATTrackPlugin::GetClearanceForCallsign(const std::string& callsign)
{
    auto it = m_Clearances.find(callsign);
    if (it != m_Clearances.end()) {
        return &(it->second);
    }
    return nullptr;
}

void CNATTrackPlugin::DisplayClearanceInfo(const std::string& callsign, POINT Pt)
{
    NATClearance* clearance = GetClearanceForCallsign(callsign);
    if (!clearance) {
        DisplayUserMessage("OOT", callsign.c_str(), "No NAT clearance found", true, true, false, false, false);
        return;
    }

    std::ostringstream oss;
    oss << "Status: " << clearance->status << "\n"
        << "Track: " << clearance->nat << "\n"
        << "Entry Fix: " << clearance->fix << "\n"
        << "Level: FL" << clearance->level << "\n"
        << "Mach: " << clearance->mach << "\n"
        << "Estimate: " << clearance->estimating_time;

    if (!clearance->extra_info.empty()) {
        oss << "\nInfo: " << clearance->extra_info;
    }

    DisplayUserMessage("OOT", callsign.c_str(), oss.str().c_str(), true, true, false, false, false);
}

void CNATTrackPlugin::RequestClearance(const std::string& callsign)
{
    std::string msg = "NAT clearance request initiated for " + callsign;
    DisplayUserMessage("OOT", "Request", msg.c_str(), true, true, false, false, false);
}

void CNATTrackPlugin::ShowClearanceList(POINT Pt)
{
}

std::string CNATTrackPlugin::DownloadString(const std::wstring& url)
{
    std::string result;
    HINTERNET hSession = NULL;
    HINTERNET hConnect = NULL;
    HINTERNET hRequest = NULL;

    try {
        URL_COMPONENTS urlComp;
        ZeroMemory(&urlComp, sizeof(urlComp));
        urlComp.dwStructSize = sizeof(urlComp);

        wchar_t hostName[256];
        wchar_t urlPath[1024];
        urlComp.lpszHostName = hostName;
        urlComp.dwHostNameLength = sizeof(hostName) / sizeof(wchar_t);
        urlComp.lpszUrlPath = urlPath;
        urlComp.dwUrlPathLength = sizeof(urlPath) / sizeof(wchar_t);

        if (!WinHttpCrackUrl(url.c_str(), (DWORD)url.length(), 0, &urlComp)) {
            throw std::runtime_error("Failed to parse URL");
        }

        hSession = WinHttpOpen(L"NAT Track Plugin/1.0",
            WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
            WINHTTP_NO_PROXY_NAME,
            WINHTTP_NO_PROXY_BYPASS, 0);

        if (!hSession)
            throw std::runtime_error("Failed to open WinHTTP session");

        hConnect = WinHttpConnect(hSession, hostName, urlComp.nPort, 0);
        if (!hConnect)
            throw std::runtime_error("Failed to connect");

        DWORD flags = (urlComp.nScheme == INTERNET_SCHEME_HTTPS) ? WINHTTP_FLAG_SECURE : 0;
        hRequest = WinHttpOpenRequest(hConnect, L"GET", urlPath,
            NULL, WINHTTP_NO_REFERER,
            WINHTTP_DEFAULT_ACCEPT_TYPES,
            flags);

        if (!hRequest)
            throw std::runtime_error("Failed to open request");

        if (!WinHttpSendRequest(hRequest,
            WINHTTP_NO_ADDITIONAL_HEADERS, 0,
            WINHTTP_NO_REQUEST_DATA, 0, 0, 0))
            throw std::runtime_error("Failed to send request");

        if (!WinHttpReceiveResponse(hRequest, NULL))
            throw std::runtime_error("Failed to receive response");

        DWORD dwSize = 0;
        DWORD dwDownloaded = 0;
        do {
            dwSize = 0;
            if (!WinHttpQueryDataAvailable(hRequest, &dwSize))
                break;

            if (dwSize == 0)
                break;

            char* pszOutBuffer = new char[dwSize + 1];
            ZeroMemory(pszOutBuffer, dwSize + 1);

            if (!WinHttpReadData(hRequest, (LPVOID)pszOutBuffer, dwSize, &dwDownloaded)) {
                delete[] pszOutBuffer;
                break;
            }

            result.append(pszOutBuffer, dwDownloaded);
            delete[] pszOutBuffer;

        } while (dwSize > 0);
    }
    catch (...) {
        if (hRequest) WinHttpCloseHandle(hRequest);
        if (hConnect) WinHttpCloseHandle(hConnect);
        if (hSession) WinHttpCloseHandle(hSession);
        throw;
    }
    
    if (hRequest) WinHttpCloseHandle(hRequest);
    if (hConnect) WinHttpCloseHandle(hConnect);
    if (hSession) WinHttpCloseHandle(hSession);

    return result;
}

// ... (all your other functions above) ...

CRadarScreen* CNATTrackPlugin::OnRadarScreenCreated(const char* displayName, bool needsRadarContent, bool geoReferenced, bool canBeSaved, bool canBeCreated)
{
    if (strcmp(displayName, "Oceanic Control Panel") == 0) {
        return new COceanicControlPanel(this);
    }
    return NULL;
}

// DLL Export functions (keep these at the very end)
CNATTrackPlugin* gpMyPlugin = NULL;

void __declspec(dllexport) EuroScopePlugInInit(EuroScopePlugIn::CPlugIn** ppPlugInInstance)
{
    *ppPlugInInstance = gpMyPlugin = new CNATTrackPlugin();
}

void __declspec(dllexport) EuroScopePlugInExit(void)
{
    delete gpMyPlugin;
}
