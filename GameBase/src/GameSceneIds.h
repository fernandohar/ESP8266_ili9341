#ifndef _GAMESCENEIDS_H_
#define _GAMESCENEIDS_H_

// Central list of scene indices (the order scenes are appended in main.cpp).
// Kept in one place so scenes can navigate to each other without pulling in
// each other's full headers. The pet's forest home is scene 0 and the game's
// central hub; the old location-menu hub scene has been removed.
#define SCENE_PET_TOTORO 0
#define SCENE_ACORN_CATCH 1
#define SCENE_SETTINGS 2
#define SCENE_TIC_TAC_TOE 3
#define SCENE_WHACK_A_MOLE 4
#define SCENE_STATUS 5
#define SCENE_GROCERY 6
#define SCENE_CAT_BUS_CROSS 7
#define SCENE_COIN_REWARD 8
#define SCENE_SLIDE_PUZZLE 9
#define SCENE_CONNECT_FOUR 10
#define SCENE_FOREST_DESCENT 11
// Date & time entry, shown at boot while the clock is not set.
#define SCENE_INITIAL_SETUP 12
#define SCENE_TRAFFIC_RACE 13
#define SCENE_FOREST_RUN 14
#define SCENE_FOREST_CAFE 15
#define SCENE_BUS_DASH 16
// Dev-only labelled gesture capture, registered only in the TINYML_GESTURE_LOG
// build and reachable from Settings. Always appended last, so it keeps the
// highest index.
#define SCENE_GESTURE_CAPTURE 17

#endif
