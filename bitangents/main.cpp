// Entry point: choose the name of your ship and the scene to load.
#include "interactive.h"

int main(int argc, char **argv) {

  return runInteractive("Boat",          // name of your ship
                        "scene3.yaml",  // scene file
                        argc, argv);
}
