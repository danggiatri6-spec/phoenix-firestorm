/**
 * @file llpanelavatarcatalog.cpp
 * @brief Local, offline-capable avatar catalog tab.
 */

#include "llviewerprecompiledheaders.h"

#include "llpanelavatarcatalog.h"

#include "llavatarcatalogstorage.h"
#include "lltextbox.h"
#include "llui.h"

#include <string>

static LLPanelInjector<LLPanelAvatarCatalog> t_avatar_catalog("avatar_catalog");

LLPanelAvatarCatalog::LLPanelAvatarCatalog()
{
}

bool LLPanelAvatarCatalog::postBuild()
{
    return getChild<LLTextBox>("catalog_empty_state") != nullptr;
}

void LLPanelAvatarCatalog::onOpen(const LLSD& key)
{
    LLPanel::onOpen(key);
    refreshStatus();
}

void LLPanelAvatarCatalog::refreshStatus()
{
    LLSD entries;
    LLTextBox* status = getChild<LLTextBox>("catalog_empty_state");
    if (!status)
    {
        return;
    }

    if (!LLAvatarCatalogStorage::load(entries))
    {
        status->setText("The local catalog is unavailable until your Inventory is loaded, "
                        "or its saved account data could not be read.");
        return;
    }

    if (entries.size() == 0)
    {
        status->setText("Your local catalog is empty. Add a saved Outfit folder to begin.");
    }
    else
    {
        status->setText(std::to_string(entries.size()) +
                        " local Outfit entries are saved for this account. "
                        "Outfit card display and folder validation are being added next.");
    }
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
