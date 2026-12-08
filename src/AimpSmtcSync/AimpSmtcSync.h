#pragma once

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX

#include <windows.h>
#include <unknwn.h>
#include <objbase.h>

#include <string>
#include <memory>

#include "apiPlugin.h"
#include "apiCore.h"
#include "apiPlayer.h"
#include "apiAlbumArt.h"
#include "apiObjects.h"
#include "apiTypes.h"
#include "apiMessages.h"
#include "apiOptions.h"
#include "SmtcSettings.h"

#define PLUGIN_NAME L"AIMP SMTC Enhanced"
#define PLUGIN_VERSION L"0.6.0-dev"
#define PLUGIN_AUTHOR L"Enhanced fork (based on kong_rolo)"
#define PLUGIN_SHORT_DESC L"Synchronizes AIMP playback info to Windows SMTC"
#define PLUGIN_FULL_DESC L"AIMP SMTC Enhanced 0.6.0 development build - Windows System Media Transport Controls integration"

class SmtcSyncManager;
class AimpMessageHook;
class SmtcOptionsFrame;

class AimpSmtcSyncPlugin : public IAIMPPlugin
{
public:
    AimpSmtcSyncPlugin();
    virtual ~AimpSmtcSyncPlugin();

    virtual HRESULT WINAPI QueryInterface(REFIID iid, void** ppvObject) override;
    virtual ULONG WINAPI AddRef() override;
    virtual ULONG WINAPI Release() override;

    virtual TChar* WINAPI InfoGet(int Index) override;
    virtual LongWord WINAPI InfoGetCategories() override;
    virtual HRESULT WINAPI Initialize(IAIMPCore* Core) override;
    virtual HRESULT WINAPI Finalize() override;
    virtual void WINAPI SystemNotification(int NotifyID, IUnknown* Data) override;

private:
    friend class AimpMessageHook;

    void SyncCurrentTrack();
    bool SetupMessageHook();
    void TeardownMessageHook();
    void HandleCoreMessage(LongWord message, int param1, void* param2);

    LONG m_refCount;
    IAIMPCore* m_core;
    std::unique_ptr<SmtcSyncManager> m_syncManager;
    IAIMPServiceMessageDispatcher* m_messageDispatcher;
    AimpMessageHook* m_messageHook;
    int m_lastPlayerState;
    SmtcFeatureSettings m_settings;
    SmtcOptionsFrame* m_optionsFrame;
    std::wstring m_settingsPath;
};

extern "C" __declspec(dllexport) HRESULT WINAPI AIMPPluginGetHeader(IAIMPPlugin** Header);
