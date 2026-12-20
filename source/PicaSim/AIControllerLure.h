#ifndef AI_CONTROLLERLURE_H
#define AI_CONTROLLERLURE_H

#include "AIController.h"
#include "GameSettings.h"

//======================================================================================================================
/// A passive aeroplane (the ROCROW lure) towed on a rope behind the player's aeroplane (or another one, see SetTug).
/// It has no controls of its own: it just trails on its rope and is what the falcon goes after.
class AIControllerLure : public AIController
{
public:
    AIControllerLure(const AIControllersSettings::AIControllerSetting& aiController, int AIControllerIndex);
    bool Init(LoadingScreenHelper* loadingScreen) OVERRIDE;
    void Terminate() OVERRIDE;
    void Reset() OVERRIDE;
    void EntityUpdate(float deltaTime, int entityLevel) OVERRIDE;
    void Relaunched() OVERRIDE;

    /// Towed by this aeroplane instead of the player's (e.g. the intro's) - call before Init
    void SetTug(Aeroplane* tug) {mTug = tug;}

private:
    void AttachToPlayer();

    const AIControllersSettings::AIControllerSetting& mAIControllerSetting;
    Aeroplane* mTug = nullptr; ///< See SetTug (null for the player's aeroplane)
};

#endif
