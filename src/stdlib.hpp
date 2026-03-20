#pragma once
#include <string>

// Returns the full C++ preamble that is injected at the top of every
// generated translation unit.  It contains all built-in DeLang standard
// library code: math, vec2, vec3, physics2d, time/rng, and file I/O.
std::string getBuiltinPreamble();