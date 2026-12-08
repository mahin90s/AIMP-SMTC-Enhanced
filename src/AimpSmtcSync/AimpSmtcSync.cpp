#include "pch.h"
#include "AimpSmtcSync.h"
#include "SmtcSyncManager.h"
#include <commctrl.h>
#include <string>
#include <functional>
#include <utility>
#include <cstdlib>

#pragma comment(lib, "Comctl32.lib")

static const GUID IID_IAIMPPlugin = {0x41494D50, 0x5072, 0x6F67, 0x72, 0x61, 0x6D, 0x00, 0x00, 0x00, 0x00, 0x00};

namespace
{
    constexpr wchar_t kSettingsSection[] = L"AIMP SMTC Enhanced";
    constexpr wchar_t kSettingsFile[] = L"AIMP-SMTC-Enhanced.ini";
    constexpr int IDC_ENABLE_SMTC = 1001;
    constexpr int IDC_SHOW_ARTWORK = 1002;
    constexpr int IDC_SYNC_SHUFFLE = 1003;
    constexpr int IDC_SYNC_REPEAT = 1004;
    constexpr int IDC_ALLOW_SEEK = 1005;
    constexpr int IDC_SEEK_STEP = 1006;

    std::wstring GetSettingsFilePath(IAIMPCore* core)
    {
        if (!core)
            return {};
        IAIMPString* profile = nullptr;
        if (FAILED(core->GetPath(AIMP_CORE_PATH_PROFILE, &profile)) || !profile)
            return {};
        std::wstring path(profile->GetData() ? profile->GetData() : L"");
        profile->Release();
        if (!path.empty() && path.back() != L'\\' && path.back() != L'/')
            path += L'\\';
        path += kSettingsFile;
        return path;
    }

    int ReadValidatedInteger(const wchar_t* key, int defaultValue, const std::wstring& path)
    {
        wchar_t buffer[32]{};
        const DWORD length = GetPrivateProfileStringW(kSettingsSection, key, L"", buffer,
            static_cast<DWORD>(_countof(buffer)), path.c_str());
        if (length == 0)
            return defaultValue;

        wchar_t* end = nullptr;
        const long value = wcstol(buffer, &end, 10);
        if (end == buffer)
            return defaultValue;
        while (*end == L' ' || *end == L'\t') ++end;
        if (*end != L' ' && *end != L'\t' && *end != L'\0')
            return defaultValue;
        if (value < -1 || value > 1'000'000)
            return defaultValue;
        return static_cast<int>(value);
    }

    bool ReadValidatedBoolean(const wchar_t* key, bool defaultValue, const std::wstring& path)
    {
        const int value = ReadValidatedInteger(key, defaultValue ? 1 : 0, path);
        return value == 0 ? false : (value == 1 ? true : defaultValue);
    }

    bool SettingsEqual(const SmtcFeatureSettings& a, const SmtcFeatureSettings& b)
    {
        return a.enabled == b.enabled &&
            a.showArtwork == b.showArtwork &&
            a.syncShuffle == b.syncShuffle &&
            a.syncRepeat == b.syncRepeat &&
            a.allowTimelineSeeking == b.allowTimelineSeeking &&
            a.seekStepSeconds == b.seekStepSeconds;
    }

    void LoadSettingsFromIni(const std::wstring& path, SmtcFeatureSettings& s)
    {
        if (path.empty())
            return;

        s.enabled = ReadValidatedBoolean(L"EnableSMTC", s.enabled, path);
        s.showArtwork = ReadValidatedBoolean(L"ShowArtwork", s.showArtwork, path);
        s.syncShuffle = ReadValidatedBoolean(L"SyncShuffle", s.syncShuffle, path);
        s.syncRepeat = ReadValidatedBoolean(L"SyncRepeat", s.syncRepeat, path);
        s.allowTimelineSeeking = ReadValidatedBoolean(L"AllowTimelineSeeking", s.allowTimelineSeeking, path);
        s.seekStepSeconds = ReadValidatedInteger(L"SeekStepSeconds", s.seekStepSeconds, path);
        NormalizeSmtcFeatureSettings(s);
    }

    bool SaveSettingsToIni(const std::wstring& path, const SmtcFeatureSettings& settings)
    {
        if (path.empty())
            return false;

        SmtcFeatureSettings normalized = settings;
        NormalizeSmtcFeatureSettings(normalized);
        auto write = [&](const wchar_t* key, bool value)
        {
            return WritePrivateProfileStringW(kSettingsSection, key, value ? L"1" : L"0", path.c_str()) != FALSE;
        };

        bool success = true;
        success = write(L"EnableSMTC", normalized.enabled) && success;
        success = write(L"ShowArtwork", normalized.showArtwork) && success;
        success = write(L"SyncShuffle", normalized.syncShuffle) && success;
        success = write(L"SyncRepeat", normalized.syncRepeat) && success;
        success = write(L"AllowTimelineSeeking", normalized.allowTimelineSeeking) && success;
        const std::wstring step = std::to_wstring(normalized.seekStepSeconds);
        success = (WritePrivateProfileStringW(kSettingsSection, L"SeekStepSeconds", step.c_str(), path.c_str()) != FALSE) && success;

        // Flush the profile API cache, then read back and compare so a failed write is not
        // silently treated as a durable preference save.
        success = (WritePrivateProfileStringW(nullptr, nullptr, nullptr, path.c_str()) != FALSE) && success;
        SmtcFeatureSettings persisted;
        LoadSettingsFromIni(path, persisted);
        return success && SettingsEqual(normalized, persisted);
    }
}

class SmtcOptionsFrame final : public IAIMPOptionsDialogFrame
{
public:
    SmtcOptionsFrame(IAIMPCore* core, SmtcFeatureSettings* settings, std::wstring* settingsPath,
        std::function<void(const SmtcFeatureSettings&)> apply)
        : m_refCount(1), m_core(core), m_settings(settings), m_settingsPath(settingsPath), m_apply(std::move(apply)), m_window(nullptr)
    {
        if (m_core) m_core->AddRef();
        if (m_settings) m_pending = *m_settings;
    }

    ~SmtcOptionsFrame()
    {
        if (m_window) DestroyWindow(m_window);
        m_window = nullptr;
        if (m_core) m_core->Release();
        m_core = nullptr;
    }

    HRESULT WINAPI QueryInterface(REFIID iid, void** ppv) override
    {
        if (!ppv) return E_POINTER;
        *ppv = nullptr;
        if (IsEqualIID(iid, IID_IUnknown) || IsEqualIID(iid, IID_IAIMPOptionsDialogFrame))
        {
            *ppv = static_cast<IAIMPOptionsDialogFrame*>(this);
            AddRef();
            return S_OK;
        }
        return E_NOINTERFACE;
    }
    ULONG WINAPI AddRef() override { return InterlockedIncrement(&m_refCount); }
    ULONG WINAPI Release() override
    {
        ULONG n = InterlockedDecrement(&m_refCount);
        if (!n) delete this;
        return n;
    }

    HRESULT WINAPI GetName(IAIMPString** value) override
    {
        if (!value) return E_POINTER;
        *value = nullptr;
        if (!m_core) return E_FAIL;
        HRESULT hr = m_core->CreateObject(IID_IAIMPString, reinterpret_cast<void**>(value));
        if (SUCCEEDED(hr) && *value)
        {
            hr = (*value)->SetData(const_cast<wchar_t*>(L"AIMP SMTC Enhanced"), 18);
            if (FAILED(hr))
            {
                (*value)->Release();
                *value = nullptr;
            }
        }
        return hr;
    }

    HWND WINAPI CreateFrame(HWND parent) override
    {
        static const wchar_t className[] = L"AimpSmtcEnhancedOptionsFrame";
        static bool registered = false;
        if (!registered)
        {
            WNDCLASSEXW wc{};
            wc.cbSize = sizeof(wc);
            wc.lpfnWndProc = WindowProc;
            wc.hInstance = GetModuleHandleW(nullptr);
            wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
            wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
            wc.lpszClassName = className;
            RegisterClassExW(&wc);
            registered = true;
        }
        m_window = CreateWindowExW(0, className, L"", WS_CHILD | WS_VISIBLE,
            0, 0, 520, 260, parent, nullptr, GetModuleHandleW(nullptr), this);
        if (m_window) BuildControls();
        return m_window;
    }

    void WINAPI DestroyFrame() override
    {
        if (m_window) DestroyWindow(m_window);
        m_window = nullptr;
    }

    void WINAPI Notification(int id) override
    {
        if (id == AIMP_SERVICE_OPTIONSDIALOG_NOTIFICATION_LOAD)
        {
            if (m_settings) m_pending = *m_settings;
            if (m_settingsPath) LoadSettingsFromIni(*m_settingsPath, m_pending);
            NormalizeSmtcFeatureSettings(m_pending);
            UpdateControls();
        }
        else if (id == AIMP_SERVICE_OPTIONSDIALOG_NOTIFICATION_SAVE)
        {
            ReadControls();
            NormalizeSmtcFeatureSettings(m_pending);
            const bool persisted = m_settingsPath && SaveSettingsToIni(*m_settingsPath, m_pending);
            if (m_settings) *m_settings = m_pending;
            if (m_apply) m_apply(m_pending);
            if (!persisted && m_window)
            {
                MessageBoxW(m_window,
                    L"AIMP SMTC Enhanced could not verify that its settings were saved. "
                    L"The selected settings are active for this session, but may not survive a restart.",
                    L"AIMP SMTC Enhanced", MB_OK | MB_ICONWARNING);
            }
        }
    }

private:
    static LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
    {
        SmtcOptionsFrame* self = reinterpret_cast<SmtcOptionsFrame*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
        if (msg == WM_NCCREATE)
        {
            auto cs = reinterpret_cast<CREATESTRUCTW*>(lp);
            self = static_cast<SmtcOptionsFrame*>(cs->lpCreateParams);
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
        }
        if (self && msg == WM_COMMAND)
        {
            const int notification = HIWORD(wp);
            if (notification == BN_CLICKED || (LOWORD(wp) == IDC_SEEK_STEP && notification == CBN_SELCHANGE))
                self->NotifyModified();
        }
        return DefWindowProcW(hwnd, msg, wp, lp);
    }

    void AddCheck(int id, const wchar_t* caption, int y)
    {
        HWND control = CreateWindowExW(0, L"BUTTON", caption,
            WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX | WS_TABSTOP,
            18, y, 470, 24, m_window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
            GetModuleHandleW(nullptr), nullptr);
        SendMessageW(control, WM_SETFONT, reinterpret_cast<WPARAM>(GetStockObject(DEFAULT_GUI_FONT)), TRUE);
    }

    void BuildControls()
    {
        AddCheck(IDC_ENABLE_SMTC, L"Enable Windows media controls (SMTC)", 18);
        AddCheck(IDC_SHOW_ARTWORK, L"Show embedded album artwork in Windows media controls", 52);
        AddCheck(IDC_SYNC_SHUFFLE, L"Synchronize shuffle between AIMP and Windows", 86);
        AddCheck(IDC_SYNC_REPEAT, L"Synchronize repeat between AIMP and Windows", 120);
        AddCheck(IDC_ALLOW_SEEK, L"Enable seeking controls in Windows media controls", 154);
        HWND label = CreateWindowExW(0, L"STATIC", L"Rewind / fast-forward interval:",
            WS_CHILD | WS_VISIBLE, 18, 194, 205, 24, m_window, nullptr, GetModuleHandleW(nullptr), nullptr);
        SendMessageW(label, WM_SETFONT, reinterpret_cast<WPARAM>(GetStockObject(DEFAULT_GUI_FONT)), TRUE);
        HWND combo = CreateWindowExW(0, WC_COMBOBOXW, L"",
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST | WS_VSCROLL,
            225, 190, 130, 140, m_window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_SEEK_STEP)),
            GetModuleHandleW(nullptr), nullptr);
        SendMessageW(combo, WM_SETFONT, reinterpret_cast<WPARAM>(GetStockObject(DEFAULT_GUI_FONT)), TRUE);
        const int intervals[] = { 5, 10, 15, 30, 60 };
        for (int seconds : intervals)
        {
            const std::wstring text = std::to_wstring(seconds) + L" seconds";
            const LRESULT index = SendMessageW(combo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(text.c_str()));
            SendMessageW(combo, CB_SETITEMDATA, static_cast<WPARAM>(index), static_cast<LPARAM>(seconds));
        }
        UpdateControls();
    }

    void UpdateControls()
    {
        if (!m_window) return;
        CheckDlgButton(m_window, IDC_ENABLE_SMTC, m_pending.enabled ? BST_CHECKED : BST_UNCHECKED);
        CheckDlgButton(m_window, IDC_SHOW_ARTWORK, m_pending.showArtwork ? BST_CHECKED : BST_UNCHECKED);
        CheckDlgButton(m_window, IDC_SYNC_SHUFFLE, m_pending.syncShuffle ? BST_CHECKED : BST_UNCHECKED);
        CheckDlgButton(m_window, IDC_SYNC_REPEAT, m_pending.syncRepeat ? BST_CHECKED : BST_UNCHECKED);
        CheckDlgButton(m_window, IDC_ALLOW_SEEK, m_pending.allowTimelineSeeking ? BST_CHECKED : BST_UNCHECKED);
        HWND combo = GetDlgItem(m_window, IDC_SEEK_STEP);
        const int count = static_cast<int>(SendMessageW(combo, CB_GETCOUNT, 0, 0));
        for (int i = 0; i < count; ++i)
        {
            if (SendMessageW(combo, CB_GETITEMDATA, static_cast<WPARAM>(i), 0) == m_pending.seekStepSeconds)
            {
                SendMessageW(combo, CB_SETCURSEL, static_cast<WPARAM>(i), 0);
                break;
            }
        }
    }

    void ReadControls()
    {
        if (!m_window) return;
        m_pending.enabled = IsDlgButtonChecked(m_window, IDC_ENABLE_SMTC) == BST_CHECKED;
        m_pending.showArtwork = IsDlgButtonChecked(m_window, IDC_SHOW_ARTWORK) == BST_CHECKED;
        m_pending.syncShuffle = IsDlgButtonChecked(m_window, IDC_SYNC_SHUFFLE) == BST_CHECKED;
        m_pending.syncRepeat = IsDlgButtonChecked(m_window, IDC_SYNC_REPEAT) == BST_CHECKED;
        m_pending.allowTimelineSeeking = IsDlgButtonChecked(m_window, IDC_ALLOW_SEEK) == BST_CHECKED;
        HWND combo = GetDlgItem(m_window, IDC_SEEK_STEP);
        const LRESULT selected = SendMessageW(combo, CB_GETCURSEL, 0, 0);
        if (selected != CB_ERR)
        {
            const LRESULT value = SendMessageW(combo, CB_GETITEMDATA, static_cast<WPARAM>(selected), 0);
            if (value != CB_ERR) m_pending.seekStepSeconds = static_cast<int>(value);
        }
    }

    void NotifyModified()
    {
        if (!m_core) return;
        IAIMPServiceOptionsDialog* service = nullptr;
        if (SUCCEEDED(m_core->QueryInterface(IID_IAIMPServiceOptionsDialog, reinterpret_cast<void**>(&service))) && service)
        {
            service->FrameModified(this);
            service->Release();
        }
    }

    LONG m_refCount;
    IAIMPCore* m_core;
    SmtcFeatureSettings* m_settings;
    std::wstring* m_settingsPath;
    std::function<void(const SmtcFeatureSettings&)> m_apply;
    SmtcFeatureSettings m_pending;
    HWND m_window;
};

class AimpMessageHook : public IAIMPMessageHook
{
public:
    explicit AimpMessageHook(AimpSmtcSyncPlugin* owner)
        : m_refCount(1)
        , m_owner(owner)
    {
    }

    HRESULT WINAPI QueryInterface(REFIID iid, void** ppvObject) override
    {
        if (!ppvObject)
            return E_POINTER;

        *ppvObject = nullptr;
        if (IsEqualIID(iid, IID_IUnknown) || IsEqualIID(iid, IID_IAIMPMessageHook))
        {
            *ppvObject = static_cast<IAIMPMessageHook*>(this);
            AddRef();
            return S_OK;
        }

        return E_NOINTERFACE;
    }

    ULONG WINAPI AddRef() override
    {
        return InterlockedIncrement(&m_refCount);
    }

    ULONG WINAPI Release() override
    {
        ULONG result = InterlockedDecrement(&m_refCount);
        if (result == 0)
        {
            delete this;
        }
        return result;
    }

    void WINAPI CoreMessage(LongWord AMessage, int AParam1, void* AParam2, HRESULT* AResult) override
    {
        (void)AResult;

        if (m_owner)
            m_owner->HandleCoreMessage(AMessage, AParam1, AParam2);
    }

private:
    LONG m_refCount;
    AimpSmtcSyncPlugin* m_owner;
};

AimpSmtcSyncPlugin::AimpSmtcSyncPlugin()
    : m_refCount(1)
    , m_core(nullptr)
    , m_messageDispatcher(nullptr)
    , m_messageHook(nullptr)
    , m_lastPlayerState(-1)
    , m_optionsFrame(nullptr)
{
    m_syncManager = std::make_unique<SmtcSyncManager>();
}

AimpSmtcSyncPlugin::~AimpSmtcSyncPlugin()
{
}

HRESULT WINAPI AimpSmtcSyncPlugin::QueryInterface(REFIID iid, void** ppvObject)
{
    if (!ppvObject)
        return E_POINTER;

    *ppvObject = nullptr;

    if (IsEqualIID(iid, IID_IUnknown) || IsEqualIID(iid, IID_IAIMPPlugin))
    {
        *ppvObject = static_cast<IAIMPPlugin*>(this);
    }
    else
    {
        return E_NOINTERFACE;
    }

    AddRef();
    return S_OK;
}

ULONG WINAPI AimpSmtcSyncPlugin::AddRef()
{
    return InterlockedIncrement(&m_refCount);
}

ULONG WINAPI AimpSmtcSyncPlugin::Release()
{
    ULONG result = InterlockedDecrement(&m_refCount);
    if (result == 0)
    {
        delete this;
    }
    return result;
}

TChar* WINAPI AimpSmtcSyncPlugin::InfoGet(int Index)
{
    switch (Index)
    {
        case AIMP_PLUGIN_INFO_NAME:
            return const_cast<TChar*>(PLUGIN_NAME);
        case AIMP_PLUGIN_INFO_AUTHOR:
            return const_cast<TChar*>(PLUGIN_AUTHOR);
        case AIMP_PLUGIN_INFO_SHORT_DESCRIPTION:
            return const_cast<TChar*>(PLUGIN_SHORT_DESC);
        case AIMP_PLUGIN_INFO_FULL_DESCRIPTION:
            return const_cast<TChar*>(PLUGIN_FULL_DESC);
        default:
            return nullptr;
    }
}

LongWord WINAPI AimpSmtcSyncPlugin::InfoGetCategories()
{
    return AIMP_PLUGIN_CATEGORY_ADDONS;
}

HRESULT WINAPI AimpSmtcSyncPlugin::Initialize(IAIMPCore* Core)
{
    m_core = Core;
    m_core->AddRef();
    m_settingsPath = GetSettingsFilePath(m_core);
    LoadSettingsFromIni(m_settingsPath, m_settings);

    m_syncManager->ApplySettings(m_settings);
    if (!m_syncManager->Initialize(m_core))
        return E_FAIL;

    m_optionsFrame = new SmtcOptionsFrame(m_core, &m_settings, &m_settingsPath,
        [this](const SmtcFeatureSettings& settings)
        {
            if (m_syncManager) m_syncManager->ApplySettings(settings);
        });
    if (m_optionsFrame)
    {
        HRESULT optionsResult = m_core->RegisterExtension(IID_IAIMPServiceOptionsDialog, m_optionsFrame);
        if (FAILED(optionsResult))
        {
            m_optionsFrame->Release();
            m_optionsFrame = nullptr;
        }
    }

    SetupMessageHook();
    SyncCurrentTrack();
    return S_OK;
}

HRESULT WINAPI AimpSmtcSyncPlugin::Finalize()
{
    TeardownMessageHook();

    if (m_core && m_optionsFrame)
    {
        m_core->UnregisterExtension(m_optionsFrame);
        m_optionsFrame->Release();
        m_optionsFrame = nullptr;
    }

    if (m_syncManager)
    {
        m_syncManager->Shutdown();
    }

    if (m_core)
    {
        m_core->Release();
        m_core = nullptr;
    }

    return S_OK;
}

void WINAPI AimpSmtcSyncPlugin::SystemNotification(int NotifyID, IUnknown* Data)
{
    (void)Data;

    switch (NotifyID)
    {
        case AIMP_SYSTEM_NOTIFICATION_SERVICE_ADDED:
            SetupMessageHook();
            SyncCurrentTrack();
            break;

        case AIMP_SYSTEM_NOTIFICATION_SERVICE_REMOVED:
            break;

        case AIMP_SYSTEM_NOTIFICATION_EXTENSION_REMOVED:
            break;
    }
}

bool AimpSmtcSyncPlugin::SetupMessageHook()
{
    try
    {
        if (!m_core)
            return false;

        if (m_messageDispatcher)
            return true;

        HRESULT hr = m_core->QueryInterface(IID_IAIMPServiceMessageDispatcher, (void**)&m_messageDispatcher);
        if (FAILED(hr) || !m_messageDispatcher)
            return false;

        m_messageHook = new AimpMessageHook(this);
        hr = m_messageDispatcher->Hook(m_messageHook);
        if (FAILED(hr))
        {
            m_messageHook->Release();
            m_messageHook = nullptr;
            m_messageDispatcher->Release();
            m_messageDispatcher = nullptr;
            return false;
        }

        return true;
    }
    catch (...)
    {
        if (m_messageHook)
        {
            m_messageHook->Release();
            m_messageHook = nullptr;
        }

        if (m_messageDispatcher)
        {
            m_messageDispatcher->Release();
            m_messageDispatcher = nullptr;
        }
        return false;
    }
}

void AimpSmtcSyncPlugin::TeardownMessageHook()
{
    if (m_messageDispatcher && m_messageHook)
    {
        m_messageDispatcher->Unhook(m_messageHook);
    }

    if (m_messageHook)
    {
        m_messageHook->Release();
        m_messageHook = nullptr;
    }

    if (m_messageDispatcher)
    {
        m_messageDispatcher->Release();
        m_messageDispatcher = nullptr;
    }
}

void AimpSmtcSyncPlugin::HandleCoreMessage(LongWord message, int param1, void* param2)
{
    (void)param2;

    try
    {
        if (!m_syncManager)
            return;

        if (message == AIMP_MSG_EVENT_PLAYER_STATE)
        {
            if (param1 != m_lastPlayerState)
            {
                m_lastPlayerState = param1;
                m_syncManager->OnPlayerStateChanged(param1);
            }

            if (param1 == AIMP_PLAYER_STATE_PLAYING || param1 == AIMP_PLAYER_STATE_PAUSED)
            {
                m_syncManager->OnTrackChanged();
            }
            return;
        }

        if (message == AIMP_MSG_EVENT_STREAM_START ||
            message == AIMP_MSG_EVENT_STREAM_START_SUBTRACK ||
            message == AIMP_MSG_EVENT_PLAYING_FILE_INFO)
        {
            SyncCurrentTrack();
            return;
        }

        if (message == AIMP_MSG_EVENT_STREAM_END)
        {
            m_syncManager->OnStreamEnded();
            return;
        }

        if (message == AIMP_MSG_EVENT_PROPERTY_VALUE)
        {
            m_syncManager->OnAimpPropertyChanged(param1);
            return;
        }

        if (message == AIMP_MSG_EVENT_CMD_STATE)
        {
            m_syncManager->OnCommandStateChanged();
            return;
        }

        if (message == AIMP_MSG_EVENT_PLAYER_UPDATE_POSITION ||
            message == AIMP_MSG_EVENT_PLAYER_UPDATE_POSITION_HR)
        {
            IAIMPServicePlayer* playerService = nullptr;
            HRESULT hr = m_core->QueryInterface(IID_IAIMPServicePlayer, (void**)&playerService);
            if (SUCCEEDED(hr) && playerService)
            {
                double position = 0;
                if (SUCCEEDED(playerService->GetPosition(&position)))
                {
                    m_syncManager->OnPlaybackPositionChanged(position);
                }
                playerService->Release();
            }
        }
    }
    catch (...)
    {
    }
}

void AimpSmtcSyncPlugin::SyncCurrentTrack()
{
    try
    {
        if (!m_syncManager || !m_core)
            return;

        IAIMPServicePlayer* playerService = nullptr;
        HRESULT hr = m_core->QueryInterface(IID_IAIMPServicePlayer, (void**)&playerService);
        if (SUCCEEDED(hr) && playerService)
        {
            int currentState = playerService->GetState();

            if (currentState != m_lastPlayerState)
            {
                m_lastPlayerState = currentState;
                m_syncManager->OnPlayerStateChanged(currentState);
            }

            if (currentState == AIMP_PLAYER_STATE_PLAYING || currentState == AIMP_PLAYER_STATE_PAUSED)
            {
                m_syncManager->OnTrackChanged();
            }

            playerService->Release();
        }
    }
    catch (...)
    {
    }
}

extern "C" __declspec(dllexport) HRESULT WINAPI AIMPPluginGetHeader(IAIMPPlugin** Header)
{
    if (!Header)
        return E_POINTER;

    *Header = new AimpSmtcSyncPlugin();
    return S_OK;
}
