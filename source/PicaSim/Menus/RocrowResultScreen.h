#ifndef ROCROW_RESULT_SCREEN_H
#define ROCROW_RESULT_SCREEN_H

#include "../GameSettings.h"

#include <string>

class RocrowRanking;

/// How a FalconryRC mission ended, for ShowRocrowResultScreen
struct RocrowResult
{
    bool mWin = false;
    float mTime = 0.0f;            ///< Mission time in seconds
    int mPoints = 0;               ///< The mission's points
    std::string mTitle;            ///< e.g. "You win!"
    std::string mText;             ///< The result in words, under the title
    int mHighlight = -1;           ///< The ranking position this mission has just taken, or -1
    Options::FalconSpecies mFalcon = Options::FALCON_PEREGRINE; ///< The falcon that hunted
};

/// The end of a FalconryRC mission: the result and the best times, over the frozen game - a panel that drops in with a
/// shining gold border, the falcon's portrait, the best times sliding in row by row with medals for the top three and
/// the new entry pulsing, and confetti for a new record or falling feathers when the falcon won. Returns when the player
/// presses OK (or Enter/Escape).
void ShowRocrowResultScreen(const RocrowResult& result, const RocrowRanking& ranking, Language language);

#endif
