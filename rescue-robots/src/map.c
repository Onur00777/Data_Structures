/*
 * map.c  -  Stage 2: the map.
 *
 * Builds the tree map of a validated maze: one TreeNode per tile, rooted at m->dock.
 * Does not touch tile->visited (no cycles exist in a valid tree; skipping parent suffices).
 */
#include <stdlib.h>
#include "rescue.h"

static TreeNode *build_node(Tile *t, TreeNode *parent)
{
    TreeNode *node = calloc(1, sizeof(*node));
    if (node == NULL)
        return NULL;

    node->tile = t;
    node->parent = parent;

    const Tile *parent_tile = (parent != NULL) ? parent->tile : NULL;
    Tile *nbrs[4] = { t->north, t->east, t->south, t->west };
    TreeNode **children[4] = { &node->north, &node->east, &node->south, &node->west };

    for (int d = 0; d < 4; d++) {
        if (nbrs[d] != NULL && nbrs[d] != parent_tile) {
            *children[d] = build_node(nbrs[d], node);
            if (*children[d] == NULL) {
                map_free(node);
                return NULL;
            }
        }
    }

    return node;
}

TreeNode *build_map(Mission *m)
{
    if (m == NULL || m->dock == NULL)
        return NULL;

    return build_node(m->dock, NULL);
}

void map_free(TreeNode *root)
{
    if (root == NULL)
        return;

    map_free(root->north);
    map_free(root->east);
    map_free(root->south);
    map_free(root->west);
    free(root);
}
