#pragma once

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX

#include <windows.h>
#include <unknwn.h>
#include <objbase.h>

#include <string>
#include <memory>
#include <functional>
#include <vector>
#include <thread>
#include <algorithm>
#include <cwchar>
#include <limits>
#include <winrt/base.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Media.h>
#include <winrt/Windows.Storage.Streams.h>
#include <roapi.h>
#include <windows.media.h>
#include <SystemMediaTransportControlsInterop.h>

#include "apiPlugin.h"
#include "apiCore.h"
#include "apiPlayer.h"
#include "apiPlaylists.h"
#include "apiAlbumArt.h"
#include "apiObjects.h"
#include "apiTypes.h"
#include "apiMessages.h"
#include "SmtcSettings.h"

enum SmtcCommandType
{
    SMTC_COMMAND_PREVIOUS = 1,
    SMTC_COMMAND_NEXT = 2,
    SMTC_COMMAND_PLAY = 3,
    SMTC_COMMAND_PAUSE = 4,
    SMTC_COMMAND_PLAY_PAUSE = 5,
    SMTC_COMMAND_STOP = 6,
    SMTC_COMMAND_FAST_FORWARD = 7,
    SMTC_COMMAND_REWIND = 8
};

class TrackInfo
{
public:
    TrackInfo();
    ~TrackInfo();

    void Clear();

    std::wstring title;
    std::wstring artist;
    std::wstring album;
    std::wstring albumArtist;
    std::wstring genre;
    std::wstring filePath;
    uint32_t trackNumber;
    uint32_t albumTrackCount;
    double duration;
    double position;
    int playerState;
    bool hasArtwork;
    std::vector<uint8_t> artworkData;

    bool IsValid() const;
    bool HasChanged(const TrackInfo& other) const;
};

inline TrackInfo::TrackInfo()
    : trackNumber(0)
    , albumTrackCount(0)
    , duration(0.0)
    , position(0.0)
    , playerState(0)
    , hasArtwork(false)
{
}

inline TrackInfo::~TrackInfo()
{
}

inline void TrackInfo::Clear()
{
    title.clear();
    artist.clear();
    album.clear();
    albumArtist.clear();
    genre.clear();
    filePath.clear();
    trackNumber = 0;
    albumTrackCount = 0;
    duration = 0.0;
    position = 0.0;
    playerState = 0;
    hasArtwork = false;
    artworkData.clear();
}

inline bool TrackInfo::IsValid() const
{
    return !title.empty() || !artist.empty() || !filePath.empty();
}

inline bool TrackInfo::HasChanged(const TrackInfo& other) const
{
    return title != other.title ||
           artist != other.artist ||
           album != other.album ||
           albumArtist != other.albumArtist ||
           genre != other.genre ||
           trackNumber != other.trackNumber ||
           albumTrackCount != other.albumTrackCount ||
           duration != other.duration ||
           playerState != other.playerState ||
           hasArtwork != other.hasArtwork ||
           artworkData != other.artworkData;
}

class WinRTUtils
{
public:
    WinRTUtils();
    ~WinRTUtils();

    bool Initialize();
    void Shutdown();

    bool IsInitialized() const;

    bool UpdateMediaInfo(const TrackInfo& trackInfo);
    bool UpdatePlaybackState(int playerState);
    bool UpdateTimeline(double position, double duration);
    bool UpdatePlaybackOptions(bool repeatEnabled, bool shuffleEnabled, double playbackRate);
    bool UpdateCommandAvailability(bool play, bool pause, bool next, bool previous, bool stop, bool seek);
    bool ClearMediaInfo();

    void SetCommandCallback(std::function<void(int)> callback);
    void SetSeekCallback(std::function<void(double)> callback);
    void SetRepeatCallback(std::function<void(winrt::Windows::Media::MediaPlaybackAutoRepeatMode)> callback);
    void SetShuffleCallback(std::function<void(bool)> callback);
    void SetTimelineSeekingEnabled(bool enabled);
    void SetPlaybackRateCallback(std::function<void(double)> callback);
    bool SendCommand(int command);
    bool SendSeekCommand(double seconds);

private:
    bool CreateHiddenWindow();
    void DestroyHiddenWindow();

    bool m_initialized;
    bool m_apartmentInitialized;
    HWND m_window;
    winrt::Windows::Media::SystemMediaTransportControls m_smtc{ nullptr };
    winrt::event_token m_buttonPressedToken{};
    winrt::event_token m_seekRequestedToken{};
    winrt::event_token m_repeatRequestedToken{};
    winrt::event_token m_shuffleRequestedToken{};
    winrt::event_token m_rateRequestedToken{};
    std::function<void(int)> m_commandCallback;
    std::function<void(double)> m_seekCallback;
    std::function<void(winrt::Windows::Media::MediaPlaybackAutoRepeatMode)> m_repeatCallback;
    std::function<void(bool)> m_shuffleCallback;
    std::function<void(double)> m_playbackRateCallback;
    bool m_timelineSeekingEnabled = true;
};

inline WinRTUtils::WinRTUtils()
    : m_initialized(false)
    , m_apartmentInitialized(false)
    , m_window(nullptr)
{
}

inline WinRTUtils::~WinRTUtils()
{
    Shutdown();
}

inline bool WinRTUtils::Initialize()
{
    if (m_initialized)
        return true;

    try
    {
        if (!CreateHiddenWindow())
            return false;

        try
        {
            winrt::init_apartment(winrt::apartment_type::single_threaded);
            m_apartmentInitialized = true;
        }
        catch (const winrt::hresult_error& ex)
        {
            if (ex.code() != RPC_E_CHANGED_MODE)
            {
                DestroyHiddenWindow();
                return false;
            }
        }

        winrt::com_ptr<ISystemMediaTransportControlsInterop> interop;
        winrt::hstring runtimeClassName = RuntimeClass_Windows_Media_SystemMediaTransportControls;
        HRESULT hr = ::RoGetActivationFactory(
            reinterpret_cast<HSTRING>(winrt::get_abi(runtimeClassName)),
            __uuidof(ISystemMediaTransportControlsInterop),
            interop.put_void());

        if (FAILED(hr) || !interop)
        {
            Shutdown();
            return false;
        }

        winrt::com_ptr<ABI::Windows::Media::ISystemMediaTransportControls> smtcAbi;
        hr = interop->GetForWindow(
            m_window,
            __uuidof(ABI::Windows::Media::ISystemMediaTransportControls),
            smtcAbi.put_void());

        if (FAILED(hr) || !smtcAbi)
        {
            Shutdown();
            return false;
        }

        m_smtc = smtcAbi.as<winrt::Windows::Media::SystemMediaTransportControls>();
        m_smtc.IsEnabled(true);
        m_smtc.IsPlayEnabled(false);
        m_smtc.IsPauseEnabled(false);
        m_smtc.IsNextEnabled(false);
        m_smtc.IsPreviousEnabled(false);
        m_smtc.IsStopEnabled(false);
        m_smtc.IsFastForwardEnabled(false);
        m_smtc.IsRewindEnabled(false);
        auto updater = m_smtc.DisplayUpdater();
        updater.Type(winrt::Windows::Media::MediaPlaybackType::Music);
        updater.AppMediaId(L"AIMP SMTC Enhanced");
        m_smtc.PlaybackStatus(winrt::Windows::Media::MediaPlaybackStatus::Stopped);
        m_smtc.AutoRepeatMode(winrt::Windows::Media::MediaPlaybackAutoRepeatMode::None);
        m_smtc.ShuffleEnabled(false);
        m_smtc.PlaybackRate(1.0);

        m_buttonPressedToken = m_smtc.ButtonPressed([this](
            winrt::Windows::Media::SystemMediaTransportControls const&,
            winrt::Windows::Media::SystemMediaTransportControlsButtonPressedEventArgs const& args)
        {
            const auto button = args.Button();
            if (button == winrt::Windows::Media::SystemMediaTransportControlsButton::Previous)
                SendCommand(SMTC_COMMAND_PREVIOUS);
            else if (button == winrt::Windows::Media::SystemMediaTransportControlsButton::Next)
                SendCommand(SMTC_COMMAND_NEXT);
            else if (button == winrt::Windows::Media::SystemMediaTransportControlsButton::Play)
                SendCommand(SMTC_COMMAND_PLAY);
            else if (button == winrt::Windows::Media::SystemMediaTransportControlsButton::Pause)
                SendCommand(SMTC_COMMAND_PAUSE);
            else if (button == winrt::Windows::Media::SystemMediaTransportControlsButton::Stop)
                SendCommand(SMTC_COMMAND_STOP);
            else if (button == winrt::Windows::Media::SystemMediaTransportControlsButton::FastForward)
                SendCommand(SMTC_COMMAND_FAST_FORWARD);
            else if (button == winrt::Windows::Media::SystemMediaTransportControlsButton::Rewind)
                SendCommand(SMTC_COMMAND_REWIND);
        });

        m_seekRequestedToken = m_smtc.PlaybackPositionChangeRequested([this](
            winrt::Windows::Media::SystemMediaTransportControls const&,
            winrt::Windows::Media::PlaybackPositionChangeRequestedEventArgs const& args)
        {
            const double seconds = static_cast<double>(args.RequestedPlaybackPosition().count()) / 10000000.0;
            if (m_timelineSeekingEnabled)
                SendSeekCommand(seconds);
        });

        m_repeatRequestedToken = m_smtc.AutoRepeatModeChangeRequested([this](
            winrt::Windows::Media::SystemMediaTransportControls const&,
            winrt::Windows::Media::AutoRepeatModeChangeRequestedEventArgs const& args)
        {
            if (m_repeatCallback)
                m_repeatCallback(args.RequestedAutoRepeatMode());
        });

        m_shuffleRequestedToken = m_smtc.ShuffleEnabledChangeRequested([this](
            winrt::Windows::Media::SystemMediaTransportControls const&,
            winrt::Windows::Media::ShuffleEnabledChangeRequestedEventArgs const& args)
        {
            if (m_shuffleCallback)
                m_shuffleCallback(args.RequestedShuffleEnabled());
        });

        m_rateRequestedToken = m_smtc.PlaybackRateChangeRequested([this](
            winrt::Windows::Media::SystemMediaTransportControls const&,
            winrt::Windows::Media::PlaybackRateChangeRequestedEventArgs const& args)
        {
            if (m_playbackRateCallback)
                m_playbackRateCallback(args.RequestedPlaybackRate());
        });

        m_initialized = true;
        return true;
    }
    catch (...)
    {
        Shutdown();
        return false;
    }
}

inline void WinRTUtils::Shutdown()
{
    // Explicitly retire the SMTC session before releasing the HWND it is associated with.
    // This prevents stale media cards when AIMP is closed, the plugin is disabled, or it is
    // initialized again during the same Windows logon session.
    if (m_smtc)
    {
        try
        {
            ClearMediaInfo();
        }
        catch (...)
        {
        }

        // Remove each event independently: one failed token removal must not leave the
        // remaining handlers registered against an object being torn down.
        try { if (m_buttonPressedToken.value != 0) m_smtc.ButtonPressed(m_buttonPressedToken); } catch (...) {}
        try { if (m_seekRequestedToken.value != 0) m_smtc.PlaybackPositionChangeRequested(m_seekRequestedToken); } catch (...) {}
        try { if (m_repeatRequestedToken.value != 0) m_smtc.AutoRepeatModeChangeRequested(m_repeatRequestedToken); } catch (...) {}
        try { if (m_shuffleRequestedToken.value != 0) m_smtc.ShuffleEnabledChangeRequested(m_shuffleRequestedToken); } catch (...) {}
        try { if (m_rateRequestedToken.value != 0) m_smtc.PlaybackRateChangeRequested(m_rateRequestedToken); } catch (...) {}
    }

    m_buttonPressedToken = {};
    m_seekRequestedToken = {};
    m_repeatRequestedToken = {};
    m_shuffleRequestedToken = {};
    m_rateRequestedToken = {};

    // Drop callbacks capturing SmtcSyncManager before the manager can be destroyed.
    m_commandCallback = {};
    m_seekCallback = {};
    m_repeatCallback = {};
    m_shuffleCallback = {};
    m_playbackRateCallback = {};

    m_smtc = nullptr;

    if (m_apartmentInitialized)
    {
        winrt::uninit_apartment();
        m_apartmentInitialized = false;
    }

    DestroyHiddenWindow();
    m_initialized = false;
}

inline bool WinRTUtils::IsInitialized() const
{
    return m_initialized;
}

inline void WinRTUtils::SetCommandCallback(std::function<void(int)> callback)
{
    m_commandCallback = callback;
}

inline bool WinRTUtils::SendCommand(int command)
{
    if (!m_commandCallback)
        return false;
    m_commandCallback(command);
    return true;
}

inline void WinRTUtils::SetSeekCallback(std::function<void(double)> callback)
{
    m_seekCallback = callback;
}

inline void WinRTUtils::SetRepeatCallback(
    std::function<void(winrt::Windows::Media::MediaPlaybackAutoRepeatMode)> callback)
{
    m_repeatCallback = callback;
}

inline void WinRTUtils::SetShuffleCallback(std::function<void(bool)> callback)
{
    m_shuffleCallback = callback;
}

inline void WinRTUtils::SetTimelineSeekingEnabled(bool enabled)
{
    m_timelineSeekingEnabled = enabled;
}

inline void WinRTUtils::SetPlaybackRateCallback(std::function<void(double)> callback)
{
    m_playbackRateCallback = callback;
}

inline bool WinRTUtils::SendSeekCommand(double seconds)
{
    if (!m_seekCallback)
        return false;
    m_seekCallback(seconds);
    return true;
}

inline bool BuildThumbnailReference(
    const std::vector<uint8_t>& data,
    winrt::Windows::Storage::Streams::RandomAccessStreamReference& outReference)
{
    bool success = false;
    winrt::Windows::Storage::Streams::RandomAccessStreamReference reference{ nullptr };
    std::thread worker([&]()
    {
        bool apartmentInitialized = false;
        try
        {
            winrt::init_apartment(winrt::apartment_type::multi_threaded);
            apartmentInitialized = true;

            auto stream = winrt::Windows::Storage::Streams::InMemoryRandomAccessStream();
            auto writer = winrt::Windows::Storage::Streams::DataWriter(stream);
            const uint8_t* begin = data.data();
            const uint8_t* end = begin + data.size();
            writer.WriteBytes(winrt::array_view<const uint8_t>(begin, end));
            writer.StoreAsync().get();
            writer.FlushAsync().get();
            writer.DetachStream();
            stream.Seek(0);

            reference = winrt::Windows::Storage::Streams::RandomAccessStreamReference::CreateFromStream(stream);
            success = true;
        }
        catch (...)
        {
            success = false;
        }

        if (apartmentInitialized)
            winrt::uninit_apartment();
    });
    worker.join();

    if (!success || !reference)
        return false;

    outReference = reference;
    return true;
}

inline bool WinRTUtils::UpdateMediaInfo(const TrackInfo& trackInfo)
{
    try
    {
        if (!m_initialized || !m_smtc)
            return false;

        auto updater = m_smtc.DisplayUpdater();
        updater.Type(winrt::Windows::Media::MediaPlaybackType::Music);
        updater.AppMediaId(L"AIMP SMTC Enhanced");

        auto props = updater.MusicProperties();
        props.Title(winrt::hstring(trackInfo.title.empty() ? L"Unknown Title" : trackInfo.title));
        props.Artist(winrt::hstring(trackInfo.artist.empty() ? L"AIMP" : trackInfo.artist));
        props.AlbumTitle(winrt::hstring(trackInfo.album));
        props.AlbumArtist(winrt::hstring(trackInfo.albumArtist));
        props.TrackNumber(trackInfo.trackNumber);
        props.AlbumTrackCount(trackInfo.albumTrackCount);

        auto genres = props.Genres();
        genres.Clear();
        size_t genreStart = 0;
        while (genreStart < trackInfo.genre.size())
        {
            size_t genreEnd = trackInfo.genre.find(L';', genreStart);
            std::wstring genre = trackInfo.genre.substr(
                genreStart,
                genreEnd == std::wstring::npos ? std::wstring::npos : genreEnd - genreStart);
            const size_t first = genre.find_first_not_of(L" \t");
            const size_t last = genre.find_last_not_of(L" \t");
            if (first != std::wstring::npos)
                genres.Append(winrt::hstring(genre.substr(first, last - first + 1)));
            if (genreEnd == std::wstring::npos)
                break;
            genreStart = genreEnd + 1;
        }

        if (trackInfo.hasArtwork && !trackInfo.artworkData.empty())
        {
            winrt::Windows::Storage::Streams::RandomAccessStreamReference thumbnail{ nullptr };
            if (BuildThumbnailReference(trackInfo.artworkData, thumbnail))
                updater.Thumbnail(thumbnail);
            else
                updater.Thumbnail(nullptr);
        }
        else
        {
            updater.Thumbnail(nullptr);
        }

        updater.Update();
        m_smtc.IsEnabled(true);
        return UpdateTimeline(trackInfo.position, trackInfo.duration);
    }
    catch (...)
    {
        return false;
    }
}

inline bool WinRTUtils::UpdatePlaybackOptions(
    bool repeatEnabled,
    bool shuffleEnabled,
    double playbackRate)
{
    try
    {
        if (!m_initialized || !m_smtc)
            return false;

        m_smtc.AutoRepeatMode(
            repeatEnabled
                ? winrt::Windows::Media::MediaPlaybackAutoRepeatMode::Track
                : winrt::Windows::Media::MediaPlaybackAutoRepeatMode::None);
        m_smtc.ShuffleEnabled(shuffleEnabled);
        m_smtc.PlaybackRate(playbackRate > 0.0 ? playbackRate : 1.0);
        return true;
    }
    catch (...)
    {
        return false;
    }
}

inline bool WinRTUtils::UpdateCommandAvailability(
    bool play,
    bool pause,
    bool next,
    bool previous,
    bool stop,
    bool seek)
{
    try
    {
        if (!m_initialized || !m_smtc)
            return false;

        m_smtc.IsPlayEnabled(play);
        m_smtc.IsPauseEnabled(pause);
        m_smtc.IsNextEnabled(next);
        m_smtc.IsPreviousEnabled(previous);
        m_smtc.IsStopEnabled(stop);
        m_smtc.IsFastForwardEnabled(seek);
        m_smtc.IsRewindEnabled(seek);
        return true;
    }
    catch (...)
    {
        return false;
    }
}

inline bool WinRTUtils::UpdatePlaybackState(int playerState)
{
    try
    {
        if (!m_initialized || !m_smtc)
            return false;

        winrt::Windows::Media::MediaPlaybackStatus status = winrt::Windows::Media::MediaPlaybackStatus::Stopped;
        if (playerState == AIMP_PLAYER_STATE_PLAYING)
            status = winrt::Windows::Media::MediaPlaybackStatus::Playing;
        else if (playerState == AIMP_PLAYER_STATE_PAUSED)
            status = winrt::Windows::Media::MediaPlaybackStatus::Paused;

        m_smtc.PlaybackStatus(status);
        return true;
    }
    catch (...)
    {
        return false;
    }
}

inline bool WinRTUtils::UpdateTimeline(double position, double duration)
{
    try
    {
        if (!m_initialized || !m_smtc)
            return false;

        const double safeDuration = duration > 0.0 ? duration : 0.0;
        const double safePosition = position > 0.0 ? position : 0.0;
        const int64_t durationTicks = static_cast<int64_t>(safeDuration * 10000000.0);
        const int64_t positionTicks = static_cast<int64_t>(safePosition * 10000000.0);

        auto timeline = winrt::Windows::Media::SystemMediaTransportControlsTimelineProperties();
        timeline.StartTime(winrt::Windows::Foundation::TimeSpan{ 0 });
        timeline.EndTime(winrt::Windows::Foundation::TimeSpan{ durationTicks });
        timeline.Position(winrt::Windows::Foundation::TimeSpan{ positionTicks });
        timeline.MinSeekTime(winrt::Windows::Foundation::TimeSpan{ 0 });
        timeline.MaxSeekTime(winrt::Windows::Foundation::TimeSpan{ durationTicks });
        m_smtc.UpdateTimelineProperties(timeline);
        return true;
    }
    catch (...)
    {
        return false;
    }
}

inline bool WinRTUtils::ClearMediaInfo()
{
    try
    {
        if (!m_initialized || !m_smtc)
            return false;

        auto updater = m_smtc.DisplayUpdater();
        updater.ClearAll();
        updater.Type(winrt::Windows::Media::MediaPlaybackType::Music);
        updater.Update();

        auto timeline = winrt::Windows::Media::SystemMediaTransportControlsTimelineProperties();
        timeline.StartTime(winrt::Windows::Foundation::TimeSpan{ 0 });
        timeline.EndTime(winrt::Windows::Foundation::TimeSpan{ 0 });
        timeline.Position(winrt::Windows::Foundation::TimeSpan{ 0 });
        timeline.MinSeekTime(winrt::Windows::Foundation::TimeSpan{ 0 });
        timeline.MaxSeekTime(winrt::Windows::Foundation::TimeSpan{ 0 });
        m_smtc.UpdateTimelineProperties(timeline);

        m_smtc.PlaybackStatus(winrt::Windows::Media::MediaPlaybackStatus::Stopped);
        m_smtc.IsPlayEnabled(false);
        m_smtc.IsPauseEnabled(false);
        m_smtc.IsNextEnabled(false);
        m_smtc.IsPreviousEnabled(false);
        m_smtc.IsStopEnabled(false);
        m_smtc.IsFastForwardEnabled(false);
        m_smtc.IsRewindEnabled(false);
        m_smtc.AutoRepeatMode(winrt::Windows::Media::MediaPlaybackAutoRepeatMode::None);
        m_smtc.ShuffleEnabled(false);
        m_smtc.PlaybackRate(1.0);
        m_smtc.IsEnabled(false);
        return true;
    }
    catch (...)
    {
        return false;
    }
}

inline bool WinRTUtils::CreateHiddenWindow()
{
    if (m_window)
        return true;

    WNDCLASSW windowClass = {};
    windowClass.lpfnWndProc = DefWindowProcW;
    windowClass.hInstance = GetModuleHandleW(nullptr);
    windowClass.lpszClassName = L"AimpSmtcEnhancedSessionWindow";
    RegisterClassW(&windowClass);

    m_window = CreateWindowExW(
        0,
        windowClass.lpszClassName,
        L"AIMP SMTC Enhanced",
        WS_OVERLAPPED,
        0,
        0,
        1,
        1,
        nullptr,
        nullptr,
        windowClass.hInstance,
        nullptr);

    return m_window != nullptr;
}

inline void WinRTUtils::DestroyHiddenWindow()
{
    if (m_window)
    {
        DestroyWindow(m_window);
        m_window = nullptr;
    }
}

struct AlbumArtRequestContext
{
    IAIMPImageContainer* container = nullptr;
};

inline void CALLBACK ReceiveAlbumArt(IAIMPImage* image, IAIMPImageContainer* imageContainer, void* userData)
{
    (void)image;
    if (!userData || !imageContainer)
        return;

    AlbumArtRequestContext* context = static_cast<AlbumArtRequestContext*>(userData);
    if (context->container)
    {
        context->container->Release();
        context->container = nullptr;
    }

    imageContainer->AddRef();
    context->container = imageContainer;
}

class SmtcSyncManager
{
public:
    SmtcSyncManager();
    ~SmtcSyncManager();

    bool Initialize(IAIMPCore* core);
    void ApplySettings(const SmtcFeatureSettings& settings);
    void Shutdown();

    void OnPlayerStateChanged(int state);
    void OnTrackChanged();
    void OnPlaybackPositionChanged(double position);
    void OnAimpPropertyChanged(int propertyId);
    void OnCommandStateChanged();
    void OnStreamEnded();

    void SyncToSmtc();
    void ClearSmtc();

private:
    bool StartWinRT();
    bool GetCurrentTrackInfo(TrackInfo& outInfo);
    bool GetPlayerService(IAIMPServicePlayer** outService);
    bool GetAlbumArt(IAIMPString* fileUri, TrackInfo& outInfo);
    bool ExecuteAimpCommand(int command);
    bool ExecuteAimpSeek(double seconds);
    bool ExecuteAimpRepeatMode(winrt::Windows::Media::MediaPlaybackAutoRepeatMode mode);
    bool ExecuteAimpShuffle(bool enabled);
    bool ExecuteAimpPlaybackRate(double rate);
    bool ReadAimpBoolProperty(int propertyId, bool& value);
    bool WriteAimpBoolProperty(int propertyId, bool value);
    bool ReadAimpFloatProperty(int propertyId, float& value);
    bool WriteAimpFloatProperty(int propertyId, float value);
    bool IsAimpCommandEnabled(int command);
    void SyncPlaybackOptionsFromAimp();
    void SyncCommandAvailabilityFromAimp();
    std::wstring GetStringFromIAIMPString(IAIMPString* aimpString);
    uint32_t ParseUnsigned(const std::wstring& value);

    IAIMPCore* m_core;
    std::unique_ptr<WinRTUtils> m_winrt;
    bool m_winrtAvailable;
    TrackInfo m_currentTrack;
    TrackInfo m_lastSyncedTrack;
    int m_lastPlayerState;
    bool m_initialized;
    SmtcFeatureSettings m_settings;
};

inline SmtcSyncManager::SmtcSyncManager()
    : m_core(nullptr)
    , m_winrtAvailable(false)
    , m_lastPlayerState(-1)
    , m_initialized(false)
    , m_settings()
{
    m_winrt = std::make_unique<WinRTUtils>();
}

inline SmtcSyncManager::~SmtcSyncManager()
{
    Shutdown();
}

inline std::wstring SmtcSyncManager::GetStringFromIAIMPString(IAIMPString* aimpString)
{
    if (!aimpString)
        return std::wstring();

    const TChar* data = aimpString->GetData();
    if (!data)
        return std::wstring();

    return std::wstring(data);
}

inline bool SmtcSyncManager::Initialize(IAIMPCore* core)
{
    if (m_initialized)
        return true;

    if (!core)
        return false;

    m_core = core;
    m_core->AddRef();
    m_initialized = true;
    StartWinRT();
    return true;
}

inline bool SmtcSyncManager::StartWinRT()
{
    if (!m_initialized || !m_settings.enabled || !m_winrt)
        return false;
    if (m_winrtAvailable && m_winrt->IsInitialized())
        return true;

    m_winrtAvailable = m_winrt->Initialize();
    if (!m_winrtAvailable)
        return false;

    m_winrt->SetCommandCallback([this](int command) { ExecuteAimpCommand(command); });
    m_winrt->SetSeekCallback([this](double seconds) { ExecuteAimpSeek(seconds); });
    m_winrt->SetRepeatCallback([this](winrt::Windows::Media::MediaPlaybackAutoRepeatMode mode)
    {
        if (m_settings.syncRepeat)
            ExecuteAimpRepeatMode(mode);
        else
            SyncPlaybackOptionsFromAimp();
    });
    m_winrt->SetShuffleCallback([this](bool enabled)
    {
        if (m_settings.syncShuffle)
            ExecuteAimpShuffle(enabled);
        else
            SyncPlaybackOptionsFromAimp();
    });
    m_winrt->SetPlaybackRateCallback([this](double rate) { ExecuteAimpPlaybackRate(rate); });
    m_winrt->SetTimelineSeekingEnabled(m_settings.allowTimelineSeeking);
    SyncPlaybackOptionsFromAimp();
    SyncCommandAvailabilityFromAimp();
    return true;
}

inline void SmtcSyncManager::ApplySettings(const SmtcFeatureSettings& settings)
{
    const bool wasEnabled = m_settings.enabled;
    m_settings = settings;

    if (!m_initialized)
        return;

    if (!m_settings.enabled)
    {
        ClearSmtc();
        if (m_winrt)
            m_winrt->Shutdown();
        m_winrtAvailable = false;
        return;
    }

    if (!wasEnabled || !m_winrtAvailable)
        StartWinRT();

    if (m_winrtAvailable && m_winrt)
    {
        m_winrt->SetTimelineSeekingEnabled(m_settings.allowTimelineSeeking);
        SyncPlaybackOptionsFromAimp();
        SyncCommandAvailabilityFromAimp();
        m_lastSyncedTrack.Clear();
        OnTrackChanged();
    }
}

inline void SmtcSyncManager::Shutdown()
{
    if (!m_initialized)
        return;

    ClearSmtc();

    if (m_winrt)
        m_winrt->Shutdown();

    m_winrtAvailable = false;

    if (m_core)
    {
        m_core->Release();
        m_core = nullptr;
    }

    m_initialized = false;
}

inline void SmtcSyncManager::OnPlayerStateChanged(int state)
{
    if (!m_initialized)
        return;

    m_lastPlayerState = state;
    m_currentTrack.playerState = state;

    if (m_winrtAvailable && m_winrt)
    {
        if (!m_winrt->UpdatePlaybackState(state))
            m_winrtAvailable = false;
    }
}

inline void SmtcSyncManager::OnTrackChanged()
{
    if (!m_initialized)
        return;

    TrackInfo newTrack;
    if (!GetCurrentTrackInfo(newTrack))
        return;

    m_currentTrack = newTrack;
    SyncToSmtc();
    SyncPlaybackOptionsFromAimp();
    SyncCommandAvailabilityFromAimp();
}

inline void SmtcSyncManager::OnPlaybackPositionChanged(double position)
{
    if (!m_initialized || !m_winrt || !m_winrtAvailable)
        return;

    m_currentTrack.position = position;
    if (!m_winrt->UpdateTimeline(m_currentTrack.position, m_currentTrack.duration))
        m_winrtAvailable = false;
}

inline void SmtcSyncManager::OnAimpPropertyChanged(int propertyId)
{
    if (propertyId == AIMP_MSG_PROPERTY_REPEAT ||
        propertyId == AIMP_MSG_PROPERTY_SHUFFLE ||
        propertyId == AIMP_MSG_PROPERTY_TEMPO)
    {
        SyncPlaybackOptionsFromAimp();
    }
}

inline void SmtcSyncManager::OnCommandStateChanged()
{
    SyncCommandAvailabilityFromAimp();
}

inline void SmtcSyncManager::OnStreamEnded()
{
    ClearSmtc();
}

inline void SmtcSyncManager::SyncToSmtc()
{
    if (!m_initialized || !m_winrt || !m_winrtAvailable)
        return;

    if (!m_currentTrack.HasChanged(m_lastSyncedTrack))
        return;

    TrackInfo mediaTrack = m_currentTrack;
    if (!m_settings.showArtwork)
    {
        mediaTrack.hasArtwork = false;
        mediaTrack.artworkData.clear();
    }

    if (!m_winrt->UpdateMediaInfo(mediaTrack) || !m_winrt->UpdatePlaybackState(m_currentTrack.playerState))
    {
        m_winrtAvailable = false;
        return;
    }

    m_lastSyncedTrack = m_currentTrack;
}

inline void SmtcSyncManager::ClearSmtc()
{
    if (m_winrtAvailable && m_winrt)
        m_winrt->ClearMediaInfo();

    m_currentTrack.Clear();
    m_lastSyncedTrack.Clear();
    m_lastPlayerState = -1;
}

inline uint32_t SmtcSyncManager::ParseUnsigned(const std::wstring& value)
{
    if (value.empty())
        return 0;

    wchar_t* end = nullptr;
    const unsigned long parsed = std::wcstoul(value.c_str(), &end, 10);
    if (end == value.c_str())
        return 0;
    return static_cast<uint32_t>(std::min<unsigned long>(parsed, std::numeric_limits<uint32_t>::max()));
}

inline bool SmtcSyncManager::GetCurrentTrackInfo(TrackInfo& outInfo)
{
    outInfo.Clear();

    IAIMPServicePlayer* playerService = nullptr;
    if (!GetPlayerService(&playerService))
        return false;

    IAIMPFileInfo* fileInfo = nullptr;
    HRESULT hr = playerService->GetInfo(&fileInfo);
    if (SUCCEEDED(hr) && fileInfo)
    {
        IAIMPString* titleStr = nullptr;
        if (SUCCEEDED(fileInfo->GetValueAsObject(AIMP_FILEINFO_PROPID_TITLE, IID_IAIMPString, (void**)&titleStr)) && titleStr)
        {
            outInfo.title = GetStringFromIAIMPString(titleStr);
            titleStr->Release();
        }

        IAIMPString* artistStr = nullptr;
        if (SUCCEEDED(fileInfo->GetValueAsObject(AIMP_FILEINFO_PROPID_ARTIST, IID_IAIMPString, (void**)&artistStr)) && artistStr)
        {
            outInfo.artist = GetStringFromIAIMPString(artistStr);
            artistStr->Release();
        }

        IAIMPString* albumStr = nullptr;
        if (SUCCEEDED(fileInfo->GetValueAsObject(AIMP_FILEINFO_PROPID_ALBUM, IID_IAIMPString, (void**)&albumStr)) && albumStr)
        {
            outInfo.album = GetStringFromIAIMPString(albumStr);
            albumStr->Release();
        }

        IAIMPString* albumArtistStr = nullptr;
        if (SUCCEEDED(fileInfo->GetValueAsObject(AIMP_FILEINFO_PROPID_ALBUMARTIST, IID_IAIMPString, (void**)&albumArtistStr)) && albumArtistStr)
        {
            outInfo.albumArtist = GetStringFromIAIMPString(albumArtistStr);
            albumArtistStr->Release();
        }

        IAIMPString* genreStr = nullptr;
        if (SUCCEEDED(fileInfo->GetValueAsObject(AIMP_FILEINFO_PROPID_GENRE, IID_IAIMPString, (void**)&genreStr)) && genreStr)
        {
            outInfo.genre = GetStringFromIAIMPString(genreStr);
            genreStr->Release();
        }

        IAIMPString* trackNumberStr = nullptr;
        if (SUCCEEDED(fileInfo->GetValueAsObject(AIMP_FILEINFO_PROPID_TRACKNUMBER, IID_IAIMPString, (void**)&trackNumberStr)) && trackNumberStr)
        {
            outInfo.trackNumber = ParseUnsigned(GetStringFromIAIMPString(trackNumberStr));
            trackNumberStr->Release();
        }

        IAIMPString* trackTotalStr = nullptr;
        if (SUCCEEDED(fileInfo->GetValueAsObject(AIMP_FILEINFO_PROPID_TRACKTOTAL, IID_IAIMPString, (void**)&trackTotalStr)) && trackTotalStr)
        {
            outInfo.albumTrackCount = ParseUnsigned(GetStringFromIAIMPString(trackTotalStr));
            trackTotalStr->Release();
        }

        fileInfo->Release();
    }

    double duration = 0;
    if (SUCCEEDED(playerService->GetDuration(&duration)))
        outInfo.duration = duration;

    double position = 0;
    if (SUCCEEDED(playerService->GetPosition(&position)))
        outInfo.position = position;

    outInfo.playerState = playerService->GetState();

    IAIMPPlaylistItem* playlistItem = nullptr;
    if (SUCCEEDED(playerService->GetPlaylistItem(&playlistItem)) && playlistItem)
    {
        IAIMPString* fileUri = nullptr;
        if (SUCCEEDED(playlistItem->GetValueAsObject(AIMP_PLAYLISTITEM_PROPID_FILENAME, IID_IAIMPString, (void**)&fileUri)) && fileUri)
        {
            outInfo.filePath = GetStringFromIAIMPString(fileUri);
            GetAlbumArt(fileUri, outInfo);
            fileUri->Release();
        }
        playlistItem->Release();
    }

    if (outInfo.title.empty() && !outInfo.filePath.empty())
    {
        size_t slashPos = outInfo.filePath.find_last_of(L"\\/");
        std::wstring fileName = slashPos == std::wstring::npos ? outInfo.filePath : outInfo.filePath.substr(slashPos + 1);
        size_t dotPos = fileName.find_last_of(L'.');
        outInfo.title = dotPos == std::wstring::npos ? fileName : fileName.substr(0, dotPos);
    }

    if (outInfo.artist.empty())
        outInfo.artist = L"AIMP";

    playerService->Release();
    return outInfo.IsValid();
}

inline bool SmtcSyncManager::GetPlayerService(IAIMPServicePlayer** outService)
{
    if (!outService || !m_core)
        return false;

    *outService = nullptr;
    HRESULT hr = m_core->QueryInterface(IID_IAIMPServicePlayer, (void**)outService);
    return SUCCEEDED(hr) && *outService != nullptr;
}

inline bool SmtcSyncManager::GetAlbumArt(IAIMPString* fileUri, TrackInfo& outInfo)
{
    if (!m_core || !fileUri)
        return false;

    IAIMPServiceAlbumArt* albumArtService = nullptr;
    HRESULT hr = m_core->QueryInterface(IID_IAIMPServiceAlbumArt, (void**)&albumArtService);
    if (FAILED(hr) || !albumArtService)
        return false;

    AlbumArtRequestContext context{};
    TTaskHandle taskId = 0;
    hr = albumArtService->Get(
        fileUri,
        nullptr,
        nullptr,
        AIMP_SERVICE_ALBUMART_FLAGS_WAITFOR,
        ReceiveAlbumArt,
        &context,
        &taskId);

    bool success = false;
    if (SUCCEEDED(hr) && context.container)
    {
        byte* raw = context.container->GetData();
        LongWord size = context.container->GetDataSize();
        if (raw && size > 0)
        {
            outInfo.artworkData.assign(raw, raw + size);
            outInfo.hasArtwork = !outInfo.artworkData.empty();
            success = outInfo.hasArtwork;
        }
    }

    if (context.container)
    {
        context.container->Release();
        context.container = nullptr;
    }

    albumArtService->Release();
    return success;
}

inline bool SmtcSyncManager::ExecuteAimpCommand(int command)
{
    if (!m_core)
        return false;

    if (command == SMTC_COMMAND_FAST_FORWARD || command == SMTC_COMMAND_REWIND)
    {
        if (!m_settings.allowTimelineSeeking)
            return false;

        IAIMPServicePlayer* playerService = nullptr;
        if (!GetPlayerService(&playerService))
            return false;

        double position = m_currentTrack.position;
        double duration = m_currentTrack.duration;
        playerService->GetPosition(&position);
        playerService->GetDuration(&duration);
        playerService->Release();

        const double step = static_cast<double>(std::clamp(m_settings.seekStepSeconds, 5, 60));
        const double target = command == SMTC_COMMAND_FAST_FORWARD
            ? position + step
            : position - step;
        return ExecuteAimpSeek(target);
    }

    IAIMPServiceMessageDispatcher* dispatcher = nullptr;
    HRESULT hr = m_core->QueryInterface(IID_IAIMPServiceMessageDispatcher, (void**)&dispatcher);
    if (FAILED(hr) || !dispatcher)
        return false;

    int aimpCommand = 0;
    if (command == SMTC_COMMAND_PREVIOUS)
        aimpCommand = AIMP_MSG_CMD_PREV;
    else if (command == SMTC_COMMAND_NEXT)
        aimpCommand = AIMP_MSG_CMD_NEXT;
    else if (command == SMTC_COMMAND_PLAY)
        aimpCommand = AIMP_MSG_CMD_PLAY;
    else if (command == SMTC_COMMAND_PAUSE)
        aimpCommand = AIMP_MSG_CMD_PAUSE;
    else if (command == SMTC_COMMAND_PLAY_PAUSE)
        aimpCommand = AIMP_MSG_CMD_PLAYPAUSE;
    else if (command == SMTC_COMMAND_STOP)
        aimpCommand = AIMP_MSG_CMD_STOP;

    bool result = false;
    if (aimpCommand != 0)
        result = SUCCEEDED(dispatcher->Send(aimpCommand, 0, nullptr));

    dispatcher->Release();
    return result;
}

inline bool SmtcSyncManager::ExecuteAimpSeek(double seconds)
{
    IAIMPServicePlayer* playerService = nullptr;
    if (!GetPlayerService(&playerService))
        return false;

    double duration = 0.0;
    if (SUCCEEDED(playerService->GetDuration(&duration)) && duration > 0.0)
        seconds = std::clamp(seconds, 0.0, duration);
    else
        seconds = std::max(0.0, seconds);

    const bool success = SUCCEEDED(playerService->SetPosition(seconds));
    if (success)
    {
        m_currentTrack.position = seconds;
        if (duration > 0.0)
            m_currentTrack.duration = duration;
        if (m_winrtAvailable && m_winrt)
        {
            if (!m_winrt->UpdateTimeline(m_currentTrack.position, m_currentTrack.duration))
                m_winrtAvailable = false;
        }
    }

    playerService->Release();
    return success;
}

inline bool SmtcSyncManager::ReadAimpBoolProperty(int propertyId, bool& value)
{
    if (!m_core)
        return false;

    IAIMPServiceMessageDispatcher* dispatcher = nullptr;
    HRESULT hr = m_core->QueryInterface(IID_IAIMPServiceMessageDispatcher, (void**)&dispatcher);
    if (FAILED(hr) || !dispatcher)
        return false;

    BOOL rawValue = FALSE;
    hr = dispatcher->Send(propertyId, AIMP_MSG_PROPVALUE_GET, &rawValue);
    dispatcher->Release();
    if (FAILED(hr))
        return false;

    value = rawValue != FALSE;
    return true;
}

inline bool SmtcSyncManager::WriteAimpBoolProperty(int propertyId, bool value)
{
    if (!m_core)
        return false;

    IAIMPServiceMessageDispatcher* dispatcher = nullptr;
    HRESULT hr = m_core->QueryInterface(IID_IAIMPServiceMessageDispatcher, (void**)&dispatcher);
    if (FAILED(hr) || !dispatcher)
        return false;

    BOOL rawValue = value ? TRUE : FALSE;
    hr = dispatcher->Send(propertyId, AIMP_MSG_PROPVALUE_SET, &rawValue);
    dispatcher->Release();
    return SUCCEEDED(hr);
}

inline bool SmtcSyncManager::ReadAimpFloatProperty(int propertyId, float& value)
{
    if (!m_core)
        return false;

    IAIMPServiceMessageDispatcher* dispatcher = nullptr;
    HRESULT hr = m_core->QueryInterface(IID_IAIMPServiceMessageDispatcher, (void**)&dispatcher);
    if (FAILED(hr) || !dispatcher)
        return false;

    hr = dispatcher->Send(propertyId, AIMP_MSG_PROPVALUE_GET, &value);
    dispatcher->Release();
    return SUCCEEDED(hr);
}

inline bool SmtcSyncManager::WriteAimpFloatProperty(int propertyId, float value)
{
    if (!m_core)
        return false;

    IAIMPServiceMessageDispatcher* dispatcher = nullptr;
    HRESULT hr = m_core->QueryInterface(IID_IAIMPServiceMessageDispatcher, (void**)&dispatcher);
    if (FAILED(hr) || !dispatcher)
        return false;

    hr = dispatcher->Send(propertyId, AIMP_MSG_PROPVALUE_SET, &value);
    dispatcher->Release();
    return SUCCEEDED(hr);
}

inline bool SmtcSyncManager::IsAimpCommandEnabled(int command)
{
    if (!m_core)
        return false;

    IAIMPServiceMessageDispatcher* dispatcher = nullptr;
    HRESULT hr = m_core->QueryInterface(IID_IAIMPServiceMessageDispatcher, (void**)&dispatcher);
    if (FAILED(hr) || !dispatcher)
        return false;

    hr = dispatcher->Send(AIMP_MSG_CMD_STATE_GET, command, nullptr);
    dispatcher->Release();
    return hr == S_OK;
}

inline void SmtcSyncManager::SyncPlaybackOptionsFromAimp()
{
    if (!m_winrtAvailable || !m_winrt)
        return;

    bool repeatEnabled = false;
    bool shuffleEnabled = false;
    float playbackRate = 1.0f;
    ReadAimpBoolProperty(AIMP_MSG_PROPERTY_REPEAT, repeatEnabled);
    ReadAimpBoolProperty(AIMP_MSG_PROPERTY_SHUFFLE, shuffleEnabled);
    ReadAimpFloatProperty(AIMP_MSG_PROPERTY_TEMPO, playbackRate);

    if (!m_settings.syncRepeat)
        repeatEnabled = false;
    if (!m_settings.syncShuffle)
        shuffleEnabled = false;

    if (!m_winrt->UpdatePlaybackOptions(repeatEnabled, shuffleEnabled, playbackRate))
        m_winrtAvailable = false;
}

inline void SmtcSyncManager::SyncCommandAvailabilityFromAimp()
{
    if (!m_winrtAvailable || !m_winrt)
        return;

    if (!m_winrt->UpdateCommandAvailability(
            IsAimpCommandEnabled(AIMP_MSG_CMD_PLAY),
            IsAimpCommandEnabled(AIMP_MSG_CMD_PAUSE),
            IsAimpCommandEnabled(AIMP_MSG_CMD_NEXT),
            IsAimpCommandEnabled(AIMP_MSG_CMD_PREV),
            IsAimpCommandEnabled(AIMP_MSG_CMD_STOP),
            m_settings.allowTimelineSeeking && m_currentTrack.duration > 0.0))
    {
        m_winrtAvailable = false;
    }
}

inline bool SmtcSyncManager::ExecuteAimpRepeatMode(
    winrt::Windows::Media::MediaPlaybackAutoRepeatMode mode)
{
    if (!m_settings.syncRepeat)
        return false;
    bool success = false;
    if (mode == winrt::Windows::Media::MediaPlaybackAutoRepeatMode::None)
        success = WriteAimpBoolProperty(AIMP_MSG_PROPERTY_REPEAT, false);
    else if (mode == winrt::Windows::Media::MediaPlaybackAutoRepeatMode::Track)
        success = WriteAimpBoolProperty(AIMP_MSG_PROPERTY_REPEAT, true);

    SyncPlaybackOptionsFromAimp();
    return success;
}

inline bool SmtcSyncManager::ExecuteAimpShuffle(bool enabled)
{
    if (!m_settings.syncShuffle)
        return false;
    const bool success = WriteAimpBoolProperty(AIMP_MSG_PROPERTY_SHUFFLE, enabled);
    SyncPlaybackOptionsFromAimp();
    return success;
}

inline bool SmtcSyncManager::ExecuteAimpPlaybackRate(double rate)
{
    const float clampedRate = static_cast<float>(std::clamp(rate, 0.8, 1.5));
    const bool success = WriteAimpFloatProperty(AIMP_MSG_PROPERTY_TEMPO, clampedRate);
    SyncPlaybackOptionsFromAimp();
    return success;
}
