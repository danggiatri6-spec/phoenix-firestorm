/**
 * @file llpanelavatarcatalog.cpp
 * @brief Local, offline-capable avatar catalog tab.
 */

#include "llviewerprecompiledheaders.h"

#include "llpanelavatarcatalog.h"

#include "llui.h"

static LLPanelInjector<LLPanelAvatarCatalog> t_avatar_catalog("avatar_catalog");

LLPanelAvatarCatalog::LLPanelAvatarCatalog()
{
}

bool LLPanelAvatarCatalog::postBuild()
{
    return true;
}

void LLPanelAvatarCatalog::onFilterSubStringChanged(
    const std::string& new_string, const std::string& old_string)
{
    // Local catalog filtering is added with the catalog data provider.
}

bool LLPanelAvatarCatalog::isActionEnabled(const LLSD& userdata)
{
    // No catalog actions are exposed until an entry has a verified
    // account/grid-scoped Inventory binding.
    return false;
}

void LLPanelAvatarCatalog::updateMenuItemsVisibility()
{
}

LLToggleableMenu* LLPanelAvatarCatalog::getGearMenu()
{
    return nullptr;
}

LLToggleableMenu* LLPanelAvatarCatalog::getSortMenu()
{
    return nullptr;
}

bool LLPanelAvatarCatalog::getTrashMenuVisible()
{
    return false;
}
