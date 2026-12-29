/*
 * main.c  -  runs one stage of the homework on a mission file and prints the results.
 * You do not need to change this file.
 *
 * Usage: ./rescue <command> <mission file> [robots]
 *
 *   check    Stage 1: is the maze a tree?                      (check_tree)
 *   map      Stage 2: build the map and check its structure    (build_map, map_free)
 *   rescue1  Stage 3: prune the map, one robot rescues everyone (prune_map, rescue_tour)
 *   rescue2  Stage 4: several robots; [robots] defaults to 1, 2, 3 and 4
 *   rescue3  Stage 5: one stretcher robot and the hospitals    (hospital_run)
 *
 * The commands map, rescue1, rescue2 and rescue3 first run check_tree and reject a maze
 * that is not a tree. check_tree marks tiles as visited, so the mission is then loaded
 * again: when build_map is called, every visited field is 0.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "rescue.h"

static void usage(const char *prog)
{
    fprintf(stderr, "usage: %s <command> <mission file> [robots]\n", prog);
    fprintf(stderr, "commands: check, map, rescue1, rescue2, rescue3\n");
}

/* ------------------------------------------------------------------ helpers */

static TreeNode *child_in(const TreeNode *n, int d)
{
    switch (d) {
    case 0:  return n->north;
    case 1:  return n->east;
    case 2:  return n->south;
    default: return n->west;
    }
}

static Tile *tile_in(const Tile *t, int d)
{
    switch (d) {
    case 0:  return t->north;
    case 1:  return t->east;
    case 2:  return t->south;
    default: return t->west;
    }
}

static int level_of(const TreeNode *n)
{
    int level = 0;
    while (n->parent != NULL) {
        n = n->parent;
        level++;
    }
    return level;
}

typedef struct {
    int nodes, height, leaves, victims, hospitals;
    int limit;              /* stop counting above this many nodes (a broken map may be cyclic) */
    const TreeNode *bad;    /* first node whose links are wrong, NULL if none */
    const char *why;
    int leaf_without_victim;
} MapStats;

/* Walks the map and checks every link against the maze. */
static void walk(const TreeNode *n, int level, MapStats *s)
{
    if (s->nodes > s->limit)
        return;
    s->nodes++;
    if (level + 1 > s->height)
        s->height = level + 1;
    if (n->tile == NULL) {
        if (s->bad == NULL) { s->bad = n; s->why = "node without a tile"; }
        return;
    }
    if (n->tile->victim != NULL)
        s->victims++;
    if (n->tile->is_hospital)
        s->hospitals++;

    int children = 0;
    for (int d = 0; d < 4; d++) {
        TreeNode *c = child_in(n, d);
        if (c == NULL)
            continue;
        children++;
        if (s->bad == NULL && c->parent != n) { s->bad = c; s->why = "parent pointer does not point back"; }
        if (s->bad == NULL && c->tile != tile_in(n->tile, d)) { s->bad = c; s->why = "child is not the neighbouring tile in its direction"; }
        if (s->bad == NULL && n->parent != NULL && c->tile == n->parent->tile) { s->bad = c; s->why = "child maps the parent's tile"; }
        walk(c, level + 1, s);
    }
    if (children == 0) {
        s->leaves++;
        if (n->tile->victim == NULL)
            s->leaf_without_victim++;
    }
}

static MapStats map_stats(const TreeNode *root, int limit)
{
    MapStats s;
    memset(&s, 0, sizeof s);
    s.limit = limit;
    if (root->parent != NULL) { s.bad = root; s.why = "the dock has a parent"; }
    walk(root, 0, &s);
    if (s.nodes > limit && s.bad == NULL) { s.bad = root; s.why = "more nodes than tiles (a cycle?)"; }
    return s;
}

static void print_victims(const TreeNode *n, int level, FILE *out)
{
    if (n->tile->victim != NULL)
        fprintf(out, "  victim %d at (%d,%d), level %d, oxygen %d\n", n->tile->victim->id,
                n->tile->row, n->tile->col, level, n->tile->victim->oxygen);
    for (int d = 0; d < 4; d++)
        if (child_in(n, d) != NULL)
            print_victims(child_in(n, d), level + 1, out);
}

static void print_hospitals(const TreeNode *n, int level, FILE *out)
{
    if (n->tile->is_hospital)
        fprintf(out, "  hospital at (%d,%d), level %d\n", n->tile->row, n->tile->col, level);
    for (int d = 0; d < 4; d++)
        if (child_in(n, d) != NULL)
            print_hospitals(child_in(n, d), level + 1, out);
}

/* Loads the mission, rejects it unless check_tree says it is a tree, loads it again. */
static Mission *load_tree(const char *path)
{
    Mission *m = mission_load(path);
    if (m == NULL)
        return NULL;
    CheckReport report;
    memset(&report, 0, sizeof report);
    int result = check_tree(m, &report);
    mission_free(m);
    if (result != 1) {
        if (result == -1)
            printf("check_tree returned -1: finish Stage 1 first\n");
        else
            printf("map rejected: %s is not a tree\n", path);
        return NULL;
    }
    return mission_load(path);
}

/* Builds the map and checks it; prints a message and returns NULL on any problem. */
static TreeNode *load_map(Mission *m)
{
    TreeNode *root = build_map(m);
    if (root == NULL) {
        printf("build_map returned NULL\n");
        return NULL;
    }
    MapStats s = map_stats(root, m->rows * m->cols);
    if (s.bad != NULL) {
        printf("map is broken: %s\n", s.why);
        return NULL;            /* the map may be cyclic: do not free it */
    }
    return root;
}

/* ------------------------------------------------------------------ commands */

static int cmd_check(const char *path)
{
    Mission *m = mission_load(path);
    if (m == NULL)
        return 1;
    CheckReport report;
    memset(&report, 0, sizeof report);
    int result = check_tree(m, &report);
    if (result == -1) {
        printf("check_tree returned -1\n");
        mission_free(m);
        return 1;
    }
    printf("tiles reached : %d / %d\n", report.tiles_reached, m->rows * m->cols);
    printf("steps         : %d\n", report.steps);
    printf("sensor faults : %d\n", report.faults);
    printf("loops         : %d\n", report.loops);
    printf("unreached     : %d\n", report.unreached);
    printf("is a tree     : %s\n", result == 1 ? "yes" : "no");
    mission_free(m);
    return 0;
}

static int cmd_map(const char *path)
{
    Mission *m = load_tree(path);
    if (m == NULL)
        return 1;
    TreeNode *root = load_map(m);
    if (root == NULL) {
        mission_free(m);
        return 1;
    }
    MapStats s = map_stats(root, m->rows * m->cols);
    int dock_children = 0;
    for (int d = 0; d < 4; d++)
        dock_children += child_in(root, d) != NULL;

    printf("map nodes     : %d / %d\n", s.nodes, m->rows * m->cols);
    printf("structure     : ok\n");
    printf("height        : %d\n", s.height);
    printf("leaves        : %d\n", s.leaves);
    printf("dock children : %d\n", dock_children);
    printf("victims       : %d\n", s.victims);
    print_victims(root, 0, stdout);
    printf("hospitals     : %d\n", s.hospitals);
    print_hospitals(root, 0, stdout);

    map_free(root);
    mission_free(m);
    return 0;
}

static int cmd_rescue1(const char *path)
{
    Mission *m = load_tree(path);
    if (m == NULL)
        return 1;
    TreeNode *root = load_map(m);
    if (root == NULL) {
        mission_free(m);
        return 1;
    }
    int before = map_stats(root, m->rows * m->cols).nodes;
    int deleted = prune_map(root);
    MapStats s = map_stats(root, m->rows * m->cols);

    printf("map nodes     : %d\n", before);
    printf("deleted nodes : %d\n", deleted);
    printf("pruned map    : %d nodes, %d leaves without a victim%s\n", s.nodes, s.leaf_without_victim,
           (s.bad != NULL || before - deleted != s.nodes) ? " (pruning is inconsistent!)" : "");
    if (s.bad != NULL) {
        printf("map is broken after pruning: %s\n", s.why);
        mission_free(m);
        return 1;
    }
    printf("\nrescue tour:\n");
    int steps = rescue_tour(root, stdout);
    printf("tour steps    : %d\n", steps);

    map_free(root);
    mission_free(m);
    return 0;
}

static void team_line(const TreeNode *root, int k)
{
    printf("\n%d robot%s:\n", k, k == 1 ? "" : "s");
    int t = team_time(root, k, stdout);
    printf("operation time: %d\n", t);
    printf("lower bound   : %d\n", lower_bound(root, k));
}

static int cmd_rescue2(const char *path, int robots)
{
    Mission *m = load_tree(path);
    if (m == NULL)
        return 1;
    TreeNode *root = load_map(m);
    if (root == NULL) {
        mission_free(m);
        return 1;
    }
    prune_map(root);
    MapStats s = map_stats(root, m->rows * m->cols);
    if (s.bad != NULL) {
        printf("map is broken after pruning: %s\n", s.why);
        mission_free(m);
        return 1;
    }

    int size = subtree_size(root);
    printf("pruned map    : %d nodes, %d passages\n", size, size - 1);
    printf("deepest victim: level %d\n", deepest_victim(root));
    const TreeNode *j = first_junction(root);
    if (j == NULL)
        printf("first junction: none\n");
    else
        printf("first junction: (%d,%d), %d steps from the dock\n", j->tile->row, j->tile->col, level_of(j));

    if (robots > 0) {
        team_line(root, robots);
    } else {
        for (int k = 1; k <= 4; k++)
            team_line(root, k);
    }

    map_free(root);
    mission_free(m);
    return 0;
}

static int cmd_rescue3(const char *path)
{
    Mission *m = load_tree(path);
    if (m == NULL)
        return 1;
    TreeNode *root = load_map(m);
    if (root == NULL) {
        mission_free(m);
        return 1;
    }
    MapStats s = map_stats(root, m->rows * m->cols);
    int saved = hospital_run(root, stdout);
    if (saved < 0)
        printf("hospital_run returned %d\n", saved);
    else
        printf("victims saved : %d / %d\n", saved, s.victims);

    map_free(root);
    mission_free(m);
    return 0;
}

int main(int argc, char **argv)
{
    if (argc < 3 || argc > 4) {
        usage(argv[0]);
        return 2;
    }
    const char *cmd = argv[1], *path = argv[2];

    if (strcmp(cmd, "rescue2") == 0) {
        int robots = 0;
        if (argc == 4) {
            robots = atoi(argv[3]);
            if (robots < 1) {
                fprintf(stderr, "robots must be at least 1\n");
                return 2;
            }
        }
        return cmd_rescue2(path, robots);
    }
    if (argc == 4) {
        usage(argv[0]);
        return 2;
    }
    if (strcmp(cmd, "check") == 0)
        return cmd_check(path);
    if (strcmp(cmd, "map") == 0)
        return cmd_map(path);
    if (strcmp(cmd, "rescue1") == 0)
        return cmd_rescue1(path);
    if (strcmp(cmd, "rescue3") == 0)
        return cmd_rescue3(path);
    usage(argv[0]);
    return 2;
}
