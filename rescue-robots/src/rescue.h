/*
 * rescue.h  -  BLG223E Homework 3: Rescue Robots
 *
 * Your data structures and the functions you implement.
 * Do not change this file: the structures and signatures are part of the assignment.
 */
#ifndef RESCUE_H
#define RESCUE_H

#include <stdio.h>
#include "rescue_sim.h"

/* ---- Stage 1: is it a tree? (check.c) ---- */

typedef struct {
    int tiles_reached;  /* the dock included */
    int steps;          /* until the robot is back at the dock */
    int faults, loops, unreached;
} CheckReport;

/* returns 1: tree, 0: not a tree, -1: error */
int check_tree(Mission *m, CheckReport *report);

/* ---- Stage 2: the map (map.c) ---- */

typedef struct TreeNode {
    Tile *tile;                                    /* the tile this node maps */
    struct TreeNode *parent;                       /* NULL for the dock */
    struct TreeNode *north, *east, *south, *west;  /* children; NULL = no child */
} TreeNode;

TreeNode *build_map(Mission *m);
void      map_free(TreeNode *root);

/* ---- Stage 3: rescue with one robot (rescue1.c) ---- */

int prune_map(TreeNode *root);                     /* deleted nodes */
int rescue_tour(const TreeNode *root, FILE *out);  /* steps */

/* ---- Stage 4: rescue with several robots (rescue2.c) ---- */

int subtree_size(const TreeNode *n);                   /* nodes in the subtree of n */
int deepest_victim(const TreeNode *root);              /* level, -1 if none */
const TreeNode *first_junction(const TreeNode *root);
int team_time(const TreeNode *root, int k, FILE *out); /* steps until all are back */
int lower_bound(const TreeNode *root, int k);

/* ---- Stage 5: hospitals (rescue3.c) ---- */

const TreeNode *nearest_hospital(const TreeNode *from);
const TreeNode *nearest_victim(const TreeNode *from);
int distance(const TreeNode *a, const TreeNode *b);
int hospital_run(const TreeNode *root, FILE *out);    /* victims saved */

#endif
