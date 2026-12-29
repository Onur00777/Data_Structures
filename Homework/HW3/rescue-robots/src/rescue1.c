/*
 * rescue1.c  -  Stage 3: rescue with one robot.
 *
 * Prunes victimless subtrees in post-order and performs a single-robot DFS rescue tour.
 */
#include <stdlib.h>
#include "rescue.h"

/*
 * Post-order helper: prunes victimless subtrees beneath node.
 * Returns 1 if node's subtree (including node itself) contains at least one victim, else 0.
 */
static int prune_subtree(TreeNode *node, int *deleted)
{
    TreeNode **children[4] = { &node->north, &node->east, &node->south, &node->west };
    int has_victim = (node->tile != NULL && node->tile->victim != NULL) ? 1 : 0;

    for (int d = 0; d < 4; d++) {
        if (*children[d] != NULL) {
            if (prune_subtree(*children[d], deleted)) {
                has_victim = 1;
            } else {
                /* All descendants of *children[d] were already freed; free the child itself. */
                free(*children[d]);
                *children[d] = NULL;
                (*deleted)++;
            }
        }
    }

    return has_victim;
}

int prune_map(TreeNode *root)
{
    if (root == NULL)
        return -1;

    int deleted = 0;
    /* The dock (root) itself is never deleted, even if the entire map has no victims. */
    (void)prune_subtree(root, &deleted);
    return deleted;
}

static int tour_dfs(const TreeNode *node, FILE *out)
{
    if (node->tile != NULL && node->tile->victim != NULL && out != NULL) {
        fprintf(out, "victim %d at (%d,%d)\n",
                node->tile->victim->id,
                node->tile->row,
                node->tile->col);
    }

    const TreeNode *children[4] = { node->north, node->east, node->south, node->west };
    int steps = 0;

    for (int d = 0; d < 4; d++) {
        if (children[d] != NULL) {
            /* 1 step to enter child + child's subtree tour + 1 step to return. */
            steps += 1 + tour_dfs(children[d], out) + 1;
        }
    }

    return steps;
}

int rescue_tour(const TreeNode *root, FILE *out)
{
    if (root == NULL)
        return -1;

    return tour_dfs(root, out);
}
