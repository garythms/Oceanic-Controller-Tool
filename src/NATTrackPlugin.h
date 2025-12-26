#pragma once
#include "EuroScopePlugIn.h"
#include <string>
#include <vector>
#include <map>
#include <set>
#include <winhttp.h>
#include <Windows.h>
#include <shellapi.h>
#include <nlohmann/json.hpp>
// Forward declaration for control panel
class COceanicControlPanel;

using json = nlohmann::json;
using namespace EuroScopePlugIn;

struct NATClearance {
    std::string callsign;
    std::string status;
    std::string nat;
    std::string fix;
    std::string level;
    std::string mach;
    std::string estimating_time;
    std::string clearance_issued;
    std::string extra_info;
    bool isNew;
    bool acknowledged;
    DWORD firstSeenTime;
    bool manualRequest;
    DWORD manualRequestTime;
};

struct AircraftData {
    std::string callsign;
    bool squawkAlertShown;
    bool newClearanceSoundPlayed;
    bool actionedSoundPlayed;
    std::string lastKnownSquawk;
    DWORD squawkViolationTime;
};

struct EntryStatus {
    std::string callsign;
    enum State { NC_YELLOW, OCA_BLUE, OCA_FLASHING_RED_WHITE } state;
    DWORD requestSentTime;
    bool soundPlayed;
};

struct ExitConflict {
    std::string callsign1;
    std::string callsign2;
    std::string exitFix;
    int timeSeparation;
    DWORD firstDetected;
    bool soundPlayed;
};

class CNATTrackPlugin : public CPlugIn
{
public:
    CNATTrackPlugin();
    virtual ~CNATTrackPlugin();
    
    virtual void OnGetTagItem(CFlightPlan FlightPlan, CRadarTarget RadarTarget, int ItemCode, int TagData, char sItemString[16], int* pColorCode, COLORREF* pRGB, double* pFontSize);
    virtual void OnFunctionCall(int FunctionId, const char* sItemString, POINT Pt, RECT Area);
    virtual void OnTimer(int Counter);
    virtual void OnFlightPlanControllerAssignedDataUpdate(CFlightPlan FlightPlan, int DataType);
    virtual bool OnCompileCommand(const char* sCommandLine);
    virtual CRadarScreen* OnRadarScreenCreated(const char* displayName, bool needsRadarContent, bool geoReferenced, bool canBeSaved, bool canBeCreated);
    // Getter for control panel
    std::map<std::string, NATClearance>& GetClearances() { return m_Clearances; }   
    
    void FetchNATData();
    void ParseNATData(const std::string& jsonData);
    NATClearance* GetClearanceForCallsign(const std::string& callsign);
    void ShowClearanceList(POINT Pt);
    void RequestClearance(const std::string& callsign);
    void DisplayClearanceInfo(const std::string& callsign, POINT Pt);
    void MarkManualRequest(const std::string& callsign);
    std::string ParseSELCAL(const std::string& remarks);
    std::string FormatSELCAL(const std::string& selcal);
    void CheckSquawk(CFlightPlan FlightPlan);
    std::string FindExitPoint(const std::string& route);
    
    // Oceanic Exit Watcher
    void CheckExitConflicts();
    int CalculateTimeToFix(CFlightPlan FlightPlan, CRadarTarget RadarTarget, const std::string& fixName);
    
    // Oceanic Entry Watcher
    void CheckEntryStatus();
    std::string FindEntryPoint(const std::string& route);
    void AcknowledgeNC(const std::string& callsign);

private:
    std::map<std::string, NATClearance> m_Clearances;
    std::map<std::string, AircraftData> m_AircraftData;
    std::map<std::string, EntryStatus> m_EntryStatus;
    std::vector<ExitConflict> m_ActiveConflicts;
    std::set<std::string> m_ExitFixes;
    std::set<std::string> m_EntryFixes;
    DWORD m_LastUpdateTime;
    DWORD m_PluginStartTime;
    const DWORD UPDATE_INTERVAL = 30000;
    const DWORD STARTUP_SOUND_DELAY = 60000;
    bool m_DataFetched;
    bool m_SoundsEnabled;
    
    std::string DownloadString(const std::wstring& url);
    void InitializeExitFixes();
    void InitializeEntryFixes();
    
    enum TAG_ITEM_TYPE {
        TAG_ITEM_NAT_STATUS = 1,
        TAG_ITEM_NAT_TRACK,
        TAG_ITEM_NAT_FIX,
        TAG_ITEM_NAT_CLEARED_LEVEL,
        TAG_ITEM_NAT_MACH,
        TAG_ITEM_NAT_ESTIMATE,
        TAG_ITEM_TIMER,
        TAG_ITEM_SELCAL,
        TAG_ITEM_SQUAWK_CHECK,
        TAG_ITEM_EXIT_POINT,
        TAG_ITEM_EXIT_CONFLICT,
        TAG_ITEM_ENTRY_STATUS
    };
    
    enum FUNCTION_TYPE {
        FUNC_NAT_MENU = 1,
        FUNC_NAT_SHOW_INFO,
        FUNC_NAT_REQUEST_CLR,
        FUNC_NAT_REFRESH,
        FUNC_NAT_ACKNOWLEDGE,
        FUNC_NAT_SEND_REQUEST,
        FUNC_MARK_REQUESTED,
        FUNC_SET_SQUAWK_2000,
        FUNC_OPEN_NATTRAK,
        FUNC_ACKNOWLEDGE_NC
    };
};
