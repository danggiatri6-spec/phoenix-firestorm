/**
 * @file llinrealmstate.cpp
 * @brief Lifecycle transitions for the optional InRealm feature.
 *
 * Copyright (C) 2026, InRealm contributors.
 * Licensed under the GNU Lesser General Public License, version 2.1.
 */

#include "llviewerprecompiledheaders.h"
#include "llinrealmstate.h"

#include <limits>

void LLInRealmState::advanceSceneContextRevision()
{
    // Reserve zero as the initial/uninitialized revision. Wrapping from the
    // maximum value to one is defined and never invokes unsigned overflow UB.
    if (mSceneContextRevision == std::numeric_limits<std::uint64_t>::max())
    {
        mSceneContextRevision = 1;
    }
    else
    {
        ++mSceneContextRevision;
        if (mSceneContextRevision == 0)
        {
            mSceneContextRevision = 1;
        }
    }
}

bool LLInRealmState::beginConnect()
{
    if (mState != EInRealmState::DISABLED)
    {
        return false;
    }

    advanceSceneContextRevision();
    mFailureReason.clear();
    mState = EInRealmState::CONNECTING;
    return true;
}

bool LLInRealmState::connectionSucceeded()
{
    if (mState != EInRealmState::CONNECTING)
    {
        return false;
    }

    mFailureReason.clear();
    mState = EInRealmState::ACTIVE;
    return true;
}

bool LLInRealmState::sessionFailed(const std::string& reason)
{
    if (mState != EInRealmState::CONNECTING &&
        mState != EInRealmState::ACTIVE)
    {
        return false;
    }

    advanceSceneContextRevision();
    mFailureReason = reason;
    mState = EInRealmState::FAILED;
    return true;
}

bool LLInRealmState::beginExit()
{
    if (mState != EInRealmState::ACTIVE &&
        mState != EInRealmState::CONNECTING)
    {
        return false;
    }

    advanceSceneContextRevision();
    mState = EInRealmState::EXITING;
    return true;
}

bool LLInRealmState::finishExit()
{
    if (mState != EInRealmState::EXITING)
    {
        return false;
    }

    advanceSceneContextRevision();
    mFailureReason.clear();
    mState = EInRealmState::DISABLED;
    return true;
}

bool LLInRealmState::resetFailure()
{
    if (mState != EInRealmState::FAILED)
    {
        return false;
    }

    advanceSceneContextRevision();
    mFailureReason.clear();
    mState = EInRealmState::DISABLED;
    return true;
}

void LLInRealmState::invalidateSceneContext()
{
    advanceSceneContextRevision();
}

void LLInRealmState::resetForViewerDisconnect()
{
    // Preserve idempotence for repeated disconnect/destructor cleanup calls.
    if (mState == EInRealmState::DISABLED && mFailureReason.empty())
    {
        return;
    }

    // Invalidate every async response captured before this disconnect.
    advanceSceneContextRevision();
    mFailureReason.clear();
    mState = EInRealmState::DISABLED;
}
