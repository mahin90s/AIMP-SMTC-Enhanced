#include "pch.h"
#include "AimpSmtcSync.h"
#include "SmtcSyncManager.h"

static const GUID IID_IAIMPPlugin = {0x41494D50, 0x5072, 0x6F67, 0x72, 0x61, 0x6D, 0x00, 0x00, 0x00, 0x00, 0x00};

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

    if (!m_syncManager->Initialize(m_core))
    {
        return E_FAIL;
    }

    SetupMessageHook();
    SyncCurrentTrack();

    return S_OK;
}

HRESULT WINAPI AimpSmtcSyncPlugin::Finalize()
{
    TeardownMessageHook();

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
