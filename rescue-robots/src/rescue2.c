/*
 * rescue2.c  -  Stage 4: rescue with several robots.
 *
 * Computes structural metrics on the pruned map and dispatches k robots at the first junction.
 */
#include <stdlib.h>
#include "rescue.h"

int subtree_size(const TreeNode *n)
{
    if (n == NULL)
        return 0;

    return 1 + subtree_size(n->north)
             + subtree_size(n->east)
             + subtree_size(n->south)
             + subtree_size(n->west);
}

static int deepest_victim_at(const TreeNode *node, int level)
{
    if (node == NULL)
        return -1;

    int best = (node->tile != NULL && node->tile->victim != NULL) ? level : -1;
    const TreeNode *children[4] = { node->north, node->east, node->south, node->west };

    for (int d = 0; d < 4; d++) {
        if (children[d] != NULL) {
            int sub = deepest_victim_at(children[d], level + 1);
            if (sub > best)
                best = sub;
        }
    }

    return best;
}

int deepest_victim(const TreeNode *root)
{
    if (root == NULL)
        return -1;

    return deepest_victim_at(root, 0);
}

const TreeNode *first_junction(const TreeNode *root)
{
    if (root == NULL)
        return NULL;

    const TreeNode *curr = root;
    while (1) {
        const TreeNode *children[4] = { curr->north, curr->east, curr->south, curr->west };
        const TreeNode *only_child = NULL;
        int count = 0;

        for (int d = 0; d < 4; d++) {
            if (children[d] != NULL) {
                count++;
                only_child = children[d];
            }
        }

        if (count != 1)
            return curr;

        curr = only_child;
    }
}

typedef struct {
    const TreeNode *node;
    int size;
    int dir;    /* 0=N, 1=E, 2=S, 3=W for tie-breaking */
    int owner;  /* assigned robot index in 0..k-1 */
} BranchInfo;

int team_time(const TreeNode *root, int k, FILE *out)
{
    if (root == NULL || k < 1)
        return -1;

    const TreeNode *junction = first_junction(root);

    /* Compute corridor length c from dock to junction. */
    int corridor_steps = 0;
    for (const TreeNode *p = junction; p != NULL && p != root; p = p->parent)
        corridor_steps++;

    /* Collect up to 4 branches at the junction in N, E, S, W order. */
    const TreeNode *children[4] = {
        junction->north, junction->east, junction->south, junction->west
    };
    BranchInfo branches[4];
    int nb = 0;

    for (int d = 0; d < 4; d++) {
        if (children[d] != NULL) {
            branches[nb].node = children[d];
            branches[nb].size = subtree_size(children[d]);
            branches[nb].dir = d;
            branches[nb].owner = -1;
            nb++;
        }
    }

    /* Sort branches largest first; break ties by N, E, S, W order (dir ascending). */
    for (int i = 0; i < nb; i++) {
        for (int j = i + 1; j < nb; j++) {
            int swap = 0;
            if (branches[j].size > branches[i].size)
                swap = 1;
            else if (branches[j].size == branches[i].size && branches[j].dir < branches[i].dir)
                swap = 1;

            if (swap) {
                BranchInfo tmp = branches[i];
                branches[i] = branches[j];
                branches[j] = tmp;
            }
        }
    }

    int *work = calloc((size_t)k, sizeof(*work));
    if (work == NULL)
        return -1;

    /* Greedy dispatch: assign each branch to the robot with the least work so far. */
    for (int i = 0; i < nb; i++) {
        int best_robot = 0;
        for (int r = 1; r < k; r++) {
            if (work[r] < work[best_robot])
                best_robot = r;
        }
        branches[i].owner = best_robot;
        work[best_robot] += 2 * branches[i].size;
    }

    int max_work = 0;
    for (int r = 0; r < k; r++) {
        if (work[r] > max_work)
            max_work = work[r];

        if (out != NULL) {
            fprintf(out, "robot %d: %d steps after the junction, branches:", r + 1, work[r]);
            for (int i = 0; i < nb; i++) {
                if (branches[i].owner == r) {
                    fprintf(out, " (%d,%d)",
                            branches[i].node->tile->row,
                            branches[i].node->tile->col);
                }
            }
            fprintf(out, "\n");
        }
    }

    free(work);
    return 2 * corridor_steps + max_work;
}

int lower_bound(const TreeNode *root, int k)
{
    if (root == NULL || k < 1)
        return -1;

    int nodes = subtree_size(root);
    int edges = nodes - 1;
    int two_e = 2 * edges;

    /* ceil(2E / k) using integer arithmetic */
    int work_bound = (two_e + k - 1) / k;

    int deepest = deepest_victim(root);
    int depth_bound = (deepest > 0) ? (2 * deepest) : 0;

    return (work_bound > depth_bound) ? work_bound : depth_bound;
}
