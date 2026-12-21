/**
 * @file llinrealmsessionowner.h
 * @brief Owns InRealm's Viewer login and Region-observation lifecycle.
 *
 * Copyright (C) 2026, InRealm contributors.
 * Licensed under the GNU Lesser General Public License, version 2.1.
 */

#ifndef LL_LLINREALMSESSIONOWNER_H
#define LL_LLINREALMSESSIONOWNER_H

#include "llinrealmstate.h"

#include <cstdint>
#include <string>

#include <boost/signals2/connection.hpp>
#include <boost/signals2/scoped_connection.hpp>

namespace InRealm
{
class RegionContextTracker
{
public:
    // Returns true only when an already-known context actually changes.
    bool observe(const std::string& region_id, std::uint64_t region_handle);
    bool clear();
    void reset();
    bool hasContext() const { return mHasContext; }

private:
    bool mHasObserved{ false };
    bool mHasContext{ false };
    std::string mRegionID;
    std::uint64_t mRegionHandle{ 0 };
};
}

class LLInRealmSessionOwner
{
public:
    LLInRealmSessionOwner() = default;
    // The scoped connection disconnects safely if the owner is destroyed.

    LLInRealmSessionOwner(const LLInRealmSessionOwner&) = delete;
    LLInRealmSessionOwner& operator=(const LLInRealmSessionOwner&) = delete;

    void start();
    void stop();

    LLInRealmState& getState() { return mState; }
    const LLInRealmState& getState() const { return mState; }

private:
    void observeCurrentRegion();
    void onRegionChanged();

    bool mStarted{ false };
    InRealm::RegionContextTracker mRegionContext;
    boost::signals2::scoped_connection mRegionChangedConnection;
    LLInRealmState mState;
};

#endif // LL_LLINREALMSESSIONOWNER_H
