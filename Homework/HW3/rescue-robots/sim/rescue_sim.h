/*
 * rescue_sim.h  -  BLG223E Rescue Robots homework: the simulated world.
 *
 * You do NOT need to read rescue_sim.c. Everything you may use is in this file.
 *
 * The maze is a grid of tiles. Rows are numbered top to bottom, columns left to
 * right, both starting at 0, and a tile is written as (row, col).
 * Each tile points to the neighbouring tile it is connected to through an open
 * passage; a NULL pointer means there is a wall in that direction.
 *
 * The only way into the maze is Mission.dock. There is no array of tiles:
 * every other tile must be reached by following pointers from the dock.
 */
#ifndef RESCUE_SIM_H
#define RESCUE_SIM_H

typedef struct Victim {
    int id;                 /* 1, 2, 3, ... */
    int oxygen;             /* minutes of oxygen left when the rescue starts;
                               the robot moves one tile per minute */
} Victim;

typedef struct Tile {
    int row, col;
    struct Tile *north, *east, *south, *west;   /* NULL = wall */
    int is_hospital;        /* 1 if there is a hospital on this tile, else 0 */
    Victim *victim;         /* NULL if nobody is waiting on this tile */
    int visited;            /* free for your own use; 0 after mission_load */
} Tile;

typedef struct MissionData MissionData;          /* simulator internals */

typedef struct {
    Tile *dock;             /* charging station: the robots start (and end) here */
    int rows, cols;         /* size of the area */
    MissionData *internal;  /* simulator internals: do not use */
} Mission;

/* Loads a mission file. Returns NULL (and prints the reason to stderr)
   if the file cannot be read or is malformed. */
Mission *mission_load(const char *path);

/* Frees everything mission_load allocated. mission_free(NULL) does nothing.
   Tiles and victims must not be used after this call. */
void mission_free(Mission *m);

#endif
