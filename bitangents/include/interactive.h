// Provided code: do not modify.
#pragma once

#include <string>

// Loads sceneFile (a name in scenes/ or a path), prints the shortest distance,
// then opens the interactive window (drag start/goal/obstacles, middle-drag to
// resize). The ship is labelled with shipName. argv may override the scene file
// and pass -n / --no-display (no window, writes bitangents.png).
int runInteractive(const std::string &shipName, const std::string &sceneFile, int argc, char **argv);
