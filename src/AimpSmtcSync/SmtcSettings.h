#pragma once

struct SmtcFeatureSettings
{
    bool enabled = true;
    bool showArtwork = true;
    bool syncShuffle = true;
    bool syncRepeat = true;
    bool allowTimelineSeeking = true;
    int seekStepSeconds = 10;
};

inline bool IsValidSmtcSeekStep(int seconds)
{
    return seconds == 5 || seconds == 10 || seconds == 15 || seconds == 30 || seconds == 60;
}

inline void NormalizeSmtcFeatureSettings(SmtcFeatureSettings& settings)
{
    // Keep persisted or externally supplied values within the choices exposed by the UI.
    if (!IsValidSmtcSeekStep(settings.seekStepSeconds))
        settings.seekStepSeconds = 10;
}
