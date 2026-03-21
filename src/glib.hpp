#pragma once
#include <string>

// Returns the full DeLang source for all built-in game libraries:
// window, draw, font, input, audio, noise, tween, tilemap.
// The parser processes this before the user's program, making all
// these APIs available without any 'add' statements.
std::string getBuiltinGLibSource();