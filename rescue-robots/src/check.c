/*
 * check.c  -  Stage 1: is it a tree?
 *
 * A scout robot walks the maze iteratively from m->dock, checking directions
 * N, E, S, W at every tile, and verifies whether the maze forms a valid tree.
 */
#include <stdlib.h>
#include "rescue.h"

/* Iterative DFS stack frame (linked stack to avoid recursion and 2D arrays). */
typedef struct WalkFrame {
    Tile *tile;             /* current tile the robot stands on */
    Tile *parent;           /* previous tile on the path from the dock (NULL at dock) */
    int back_dir;           /* direction from tile back to parent (-1 at dock) */
    int next_dir;           /* next direction index to inspect: 0=N, 1=E, 2=S, 3=W */
    struct WalkFrame *prev; /* link to parent frame on the return stack */
} WalkFrame;

/* Returns the neighbouring tile pointer of t in direction d (0=N, 1=E, 2=S, 3=W). */
static Tile *  tile_neighbor(const Tile *t, int d)
{
    switch (d) {
    case 0:  return t->north;
    case 1:  return t->east;
    case 2:  return t->south;
    default: return t->west;
    }
}

/* Frees any remaining stack frames (used on allocation failure). */
static void free_stack(WalkFrame *top)
{
    while (top != NULL) {
        WalkFrame *prev = top->prev;
        free(top);
        top = prev;
    }
}

int check_tree(Mission *m, CheckReport *report)
{
    if (m == NULL || report == NULL || m->dock == NULL || m->rows <= 0 || m->cols <= 0)
        return -1;

    WalkFrame *top = malloc(sizeof(*top));
    if (top == NULL)
        return -1;

    int tiles_reached = 1;
    int steps = 0;
    int faults = 0;
    int loops = 0;

    m->dock->visited = tiles_reached;
    top->tile = m->dock;
    top->parent = NULL;
    top->back_dir = -1;
    top->next_dir = 0;
    top->prev = NULL;

    while (top != NULL) {
        if (top->next_dir == 4) {
            /* All 4 directions handled: step back to previous tile (unless at dock). */
            WalkFrame *done = top;
            top = top->prev;
            free(done);
            if (top != NULL)
                steps++;
            continue;
        }

        int d = top->next_dir++;
        Tile *curr = top->tile;
        Tile *nb = tile_neighbor(curr, d);

        /* Skip solid walls and the passage we just stepped through from parent. */
        if (nb == NULL)
            continue;
        if (d == top->back_dir && nb == top->parent)
            continue;

        /* Opposite direction: N(0)<->S(2), E(1)<->W(3). */
        int opp = (d + 2) % 4;
        int reciprocal = (tile_neighbor(nb, opp) == curr);
        if (!reciprocal)
            faults++;

        if (nb->visited != 0) {
            /*
             * Open passage to an already-visited tile -> loop.
             * Reciprocal loop passages are seen from both endpoints; count only
             * when looking toward an ancestor/earlier tile (nb->visited < curr->visited).
             * Non-reciprocal loop passages are only open from this side, so count once here.
             */
            if (!reciprocal || nb->visited < curr->visited || (nb == curr && d < opp))
                loops++;
        } else {
            /* Unvisited neighbour: step into it (1 step) and explore its branch first. */
            WalkFrame *next_frame = malloc(sizeof(*next_frame));
            if (next_frame == NULL) {
                free_stack(top);
                return -1;
            }
            steps++;
            tiles_reached++;
            nb->visited = tiles_reached;

            next_frame->tile = nb;
            next_frame->parent = curr;
            next_frame->back_dir = opp;
            next_frame->next_dir = 0;
            next_frame->prev = top;
            top = next_frame;
        }
    }

    int unreached = m->rows * m->cols - tiles_reached;

    report->tiles_reached = tiles_reached;
    report->steps = steps;
    report->faults = faults;
    report->loops = loops;
    report->unreached = unreached;

    return (faults == 0 && loops == 0 && unreached == 0) ? 1 : 0;
}
