/*
 * rescue3.c  -  Stage 5: hospitals.
 *
 * Stretcher-robot rescue on the full (unpruned) tree map using tree BFS and LCA distance.
 */
#include <stdlib.h>
#include "rescue.h"

typedef struct {
    const TreeNode *node;
    const TreeNode *came_from; /* prevents backtracking in the tree without mutating visited */
} BfsEntry;

/*
 * Outward tree BFS from `from`, checking neighbours in exact tie-break order:
 * parent first, then children in N, E, S, W order.
 * want_hospital = 1 searches for a hospital; want_hospital = 0 searches for an unvisited victim.
 */
static const TreeNode *bfs_nearest(const TreeNode *from, int want_hospital)
{
    if (from == NULL)
        return NULL;

    size_t cap = 64;
    size_t head = 0, tail = 0;
    BfsEntry *queue = malloc(cap * sizeof(*queue));
    if (queue == NULL)
        return NULL;

    queue[tail].node = from;
    queue[tail].came_from = NULL;
    tail++;

    while (head < tail) {
        BfsEntry cur = queue[head++];
        const TreeNode *u = cur.node;

        if (u->tile != NULL) {
            if (want_hospital) {
                if (u->tile->is_hospital) {
                    free(queue);
                    return u;
                }
            } else {
                if (u->tile->victim != NULL && u->tile->visited == 0) {
                    free(queue);
                    return u;
                }
            }
        }

        const TreeNode *adj[5] = {
            u->parent, u->north, u->east, u->south, u->west
        };

        for (int i = 0; i < 5; i++) {
            const TreeNode *v = adj[i];
            if (v == NULL || v == cur.came_from)
                continue;

            if (tail == cap) {
                size_t new_cap = cap * 2;
                BfsEntry *grown = realloc(queue, new_cap * sizeof(*grown));
                if (grown == NULL) {
                    free(queue);
                    return NULL;
                }
                queue = grown;
                cap = new_cap;
            }

            queue[tail].node = v;
            queue[tail].came_from = u;
            tail++;
        }
    }

    free(queue);
    return NULL;
}

const TreeNode *nearest_hospital(const TreeNode *from)
{
    return bfs_nearest(from, 1);
}

const TreeNode *nearest_victim(const TreeNode *from)
{
    return bfs_nearest(from, 0);
}

static int node_depth_and_root(const TreeNode *n, const TreeNode **out_root)
{
    int d = 0;
    while (n->parent != NULL) {
        n = n->parent;
        d++;
    }
    *out_root = n;
    return d;
}

int distance(const TreeNode *a, const TreeNode *b)
{
    if (a == NULL || b == NULL)
        return -1;

    const TreeNode *root_a = NULL, *root_b = NULL;
    int da = node_depth_and_root(a, &root_a);
    int db = node_depth_and_root(b, &root_b);
    if (root_a != root_b)
        return -1;

    int steps = 0;
    while (da > db) {
        a = a->parent;
        da--;
        steps++;
    }
    while (db > da) {
        b = b->parent;
        db--;
        steps++;
    }
    while (a != b) {
        a = a->parent;
        b = b->parent;
        steps += 2;
    }

    return steps;
}

int hospital_run(const TreeNode *root, FILE *out)
{
    if (root == NULL)
        return -1;

    /* If no hospital exists anywhere in the tree, return -1. */
    if (nearest_hospital(root) == NULL)
        return -1;

    const TreeNode *curr = root;
    int minute = 0;
    int saved = 0;

    while (1) {
        const TreeNode *vnode = nearest_victim(curr);
        if (vnode == NULL)
            break;

        int to_victim = distance(curr, vnode);
        if (to_victim < 0)
            return -1;
        minute += to_victim;
        int pickup_time = minute;

        /* Mark victim's tile as visited upon pickup. */
        vnode->tile->visited = 1;

        int oxygen = vnode->tile->victim->oxygen;
        int is_saved = (pickup_time <= oxygen);
        if (is_saved)
            saved++;

        const TreeNode *hnode = nearest_hospital(vnode);
        if (hnode == NULL)
            return -1;

        int to_hosp = distance(vnode, hnode);
        if (to_hosp < 0)
            return -1;
        minute += to_hosp;

        if (out != NULL) {
            fprintf(out,
                    "victim %d picked up at minute %d (oxygen %d): %s, hospital (%d,%d) at minute %d\n",
                    vnode->tile->victim->id,
                    pickup_time,
                    oxygen,
                    is_saved ? "saved" : "too late",
                    hnode->tile->row,
                    hnode->tile->col,
                    minute);
        }

        curr = hnode;
    }

    return saved;
}
