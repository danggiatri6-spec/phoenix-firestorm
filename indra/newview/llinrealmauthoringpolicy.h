#pragma once

#include <string>

// Dependency-free Player-mode authoring classification rules shared by native
// menu listeners, inventory actions and the standalone C++ policy unit tests
// (tests/creator_player_guard). Player mode is read-only for world authoring;
// normal Player capabilities (outfits, wearables, categories, notecards,
// gestures, sky/water presets, chat) are deliberately NOT classified here.
namespace inrealm_authoring
{
    inline bool isInventoryAuthoringType(const std::string& type_name)
    {
        return type_name == "lsl" || type_name == "material";
    }

    inline bool isUploadLocationAction(const std::string& action)
    {
        // Matches upload_texture/upload_sound/upload_model/upload_bulk and any
        // future upload_* context action; leaves def_* folder prefs alone.
        return action.compare(0, 7, "upload_") == 0;
    }

    inline bool canPerformAuthoring(bool creator_mode_enabled, bool is_authoring_action)
    {
        return !is_authoring_action || creator_mode_enabled;
    }
}
