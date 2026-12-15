#ifndef GLOBAL_CONSTS_H
#define GLOBAL_CONSTS_H

const int RELOADING_TIME = 1000;

const int MAP_SIZE_X_FULL = 1500;
const int MAP_SIZE_X_10 = MAP_SIZE_X_FULL/10 - 1;
const int MAP_SIZE_Y_FULL = 1500;
const int MAP_SIZE_Y_10 = MAP_SIZE_Y_FULL/10 - 1;


// the part of the map the game shows, whatever the window's size: the view zooms to fit it (black bars fill the
// rest), so a bigger window never shows more, and the bot's view, which is the same size, stays fair. Its shape
// fills a 16:9 window above the bar
const int GAME_VIEW_WIDTH = 1200;
const int GAME_VIEW_HEIGHT = 580;

enum guns {
    PISTOL,
    RIFLE,
    SHOTGUN,
    SNIPER
};

#endif // GLOBAL_CONSTS_H
