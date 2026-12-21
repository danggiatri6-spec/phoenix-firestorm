/**
 * @file llinrealmstate.h
 * @brief Isolated lifecycle state for the optional InRealm feature.
 *
 * Copyright (C) 2026, InRealm contributors.
 * Licensed under the GNU Lesser General Public License, version 2.1.
 */

#ifndef LL_LLINREALMSTATE_H
#define LL_LLINREALMSTATE_H

#include <cstdint>
#include <string>

enum class EInRealmState
{
    DISABLED,
    CONNECTING,
    ACTIVE,
    EXITING,
    FAILED
};

/**
 * Viewer-independent lifecycle state.
 *
 * This class deliberately does not own scene descriptors, LLSD, Region
 * objects, visibility policy, or rendering state. Those belong to the
 * transport/scene integration layers.
 */
class LLInRealmState
{
public:
    LLInRealmState() = default;

    EInRealmState getState() const { return mState; }
    bool isEnabled() const { return mState == EInRealmState::ACTIVE; }
    bool isBusy() const
    {
        return mState == EInRealmState::CONNECTING ||
               mState == EInRealmState::EXITING;
    }

    const std::string& getFailureReason() const { return mFailureReason; }
    std::uint64_t getSceneContextRevision() const { return mSceneContextRevision; }

    bool beginConnect();
    bool connectionSucceeded();
    bool sessionFailed(const std::string& reason);
    bool beginExit();
    bool finishExit();
    bool resetFailure();

    // Invalidates asynchronous work tied to the previous Region/session.
    void invalidateSceneContext();

    // Called before LLAgent::cleanup(). Safe and deterministic when repeated.
    void resetForViewerDisconnect();

private:
    void advanceSceneContextRevision();

    EInRealmState mState{ EInRealmState::DISABLED };
    std::string mFailureReason;
    std::uint64_t mSceneContextRevision{ 0 };
};

#endif // LL_LLINREALMSTATE_H
