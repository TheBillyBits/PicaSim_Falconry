#ifndef FALCONMENU_H
#define FALCONMENU_H

#include "../GameSettings.h"

/// The falconry modes: choose the falcon that hunts - the peregrine or the gyrfalcon - each a button with its portrait.
/// The current choice (Options::mFalconSpecies) is shown framed. Returns false if the player went back instead, leaving
/// the choice as it was.
bool DisplayFalconMenu(struct GameSettings& gameSettings);

#endif
