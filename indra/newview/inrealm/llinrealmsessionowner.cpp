/**
 * @file llinrealmsessionowner.cpp
 * @brief Viewer-side owner for InRealm state and Region observation.
 *
 * Copyright (C) 2026, InRealm contributors.
 * Licensed under the GNU Lesser General Public License, version 2.1.
 */

#include "llviewerprecompiledheaders.h"
#include "llinrealmsessionowner.h"

#include "llagent.h"
#include "llviewerregion.h"


bool InRealm::RegionContextTracker::observe(
    const std::string& region_id,
    std::uint64_t region_handle)
{
    const bool changed = mHasObserved &&
        (!mHasContext || mRegionID != region_id || mRegionHandle != region_handle);

    mHasObserved = true;
    mHasContext = true;
    mRegionID = region_id;
    mRegionHandle = region_handle;
    return changed;
}

bool InRealm::RegionContextTracker::clear()
{
    const bool had_context = mHasContext;
    mHasContext = false;
    mRegionID.clear();
    mRegionHandle = 0;
    return had_context;
}

void InRealm::RegionContextTracker::reset()
{
    mHasObserved = false;
    mHasContext = false;
    mRegionID.clear();
    mRegionHandle = 0;
}

void LLInRealmSessionOwner::start()
{
    if (mStarted)
    {
        return;
    }

    // Snapshot the initial Region before subscribing. Both operations run on
    // the Viewer main thread, matching LLAgent's Region signal contract.
    observeCurrentRegion();
    mRegionChangedConnection = gAgent.addRegionChangedCallback(
        [this]()
        {
            onRegionChanged();
        });
    mStarted = true;
}

void LLInRealmSessionOwner::stop()
{
    // Disconnect the callback before clearing the session context.
    if (mRegionChangedConnection.connected())
    {
        mRegionChangedConnection.disconnect();
    }

    mStarted = false;
    mRegionContext.reset();
    mState.resetForViewerDisconnect();
}

void LLInRealmSessionOwner::observeCurrentRegion()
{
    LLViewerRegion* regionp = gAgent.getRegion();
    if (!regionp)
    {
        mRegionContext.clear();
        return;
    }

    mRegionContext.observe(
        regionp->getRegionID().asString(),
        regionp->getHandle());
}

void LLInRealmSessionOwner::onRegionChanged()
{
    LLViewerRegion* regionp = gAgent.getRegion();
    if (!regionp)
    {
        if (mRegionContext.clear())
        {
            mState.invalidateSceneContext();
        }
        return;
    }

    if (mRegionContext.observe(
            regionp->getRegionID().asString(),
            regionp->getHandle()))
    {
        mState.invalidateSceneContext();
    }
}
