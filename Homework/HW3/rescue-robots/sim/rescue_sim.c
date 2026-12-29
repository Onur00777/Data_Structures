/*
 * rescue_sim.c  -  BLG223E Rescue Robots homework: the simulated world.
 * Students do not need to read or change this file.
 *
 * Mission file format:
 *     MISSION 2
 *     rows cols
 *     dock_row dock_col
 *     rows lines of cols integers: open directions of each tile (N=1 E=2 S=4 W=8)
 *     H, then H lines "row col"                  (hospitals)
 *     V, then V lines "id row col oxygen"        (victims)
 *
 * Each tile's pointers follow that tile's own entry, so the file can describe
 * links that are not reciprocal (a faulty sensor), exactly as a real map could.
 * Open directions that point outside the area are ignored (treated as walls).
 */
#include "rescue_sim.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct MissionData {
    Tile *tiles;            /* rows * cols tiles, row-major */
    Victim *victims;
    int victim_count;
};

enum { BIT_N = 1, BIT_E = 2, BIT_S = 4, BIT_W = 8 };

static int read_int(FILE *f, int *out, const char *what, const char *path)
{
    if (fscanf(f, "%d", out) != 1) {
        fprintf(stderr, "mission_load: %s: could not read %s\n", path, what);
        return 0;
    }
    return 1;
}

void mission_free(Mission *m)
{
    if (m == NULL)
        return;
    if (m->internal != NULL) {
        free(m->internal->tiles);
        free(m->internal->victims);
        free(m->internal);
    }
    free(m);
}

Mission *mission_load(const char *path)
{
    FILE *f = fopen(path, "r");
    if (f == NULL) {
        fprintf(stderr, "mission_load: cannot open %s\n", path);
        return NULL;
    }

    Mission *m = calloc(1, sizeof *m);
    MissionData *d = calloc(1, sizeof *d);
    if (m == NULL || d == NULL) {
        free(m);
        free(d);
        fclose(f);
        fprintf(stderr, "mission_load: out of memory\n");
        return NULL;
    }
    m->internal = d;

    char magic[16] = {0};
    int version = 0, rows, cols, dr, dc, h, v;
    if (fscanf(f, "%15s %d", magic, &version) != 2 || strcmp(magic, "MISSION") != 0 || version != 2) {
        fprintf(stderr, "mission_load: %s is not a mission file\n", path);
        goto fail;
    }
    if (!read_int(f, &rows, "rows", path) || !read_int(f, &cols, "cols", path) ||
        !read_int(f, &dr, "dock row", path) || !read_int(f, &dc, "dock col", path))
        goto fail;
    if (rows <= 0 || cols <= 0 || rows > 1000 || cols > 1000 ||
        dr < 0 || dr >= rows || dc < 0 || dc >= cols) {
        fprintf(stderr, "mission_load: %s: invalid header values\n", path);
        goto fail;
    }

    d->tiles = calloc((size_t)rows * cols, sizeof(Tile));
    if (d->tiles == NULL) {
        fprintf(stderr, "mission_load: out of memory\n");
        goto fail;
    }

    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < cols; c++) {
            int bits;
            if (!read_int(f, &bits, "tile directions", path))
                goto fail;
            if (bits < 0 || bits > 15) {
                fprintf(stderr, "mission_load: %s: tile (%d, %d) has invalid value %d\n", path, r, c, bits);
                goto fail;
            }
            Tile *t = &d->tiles[r * cols + c];
            t->row = r;
            t->col = c;
            t->north = (bits & BIT_N) && r > 0        ? &d->tiles[(r - 1) * cols + c] : NULL;
            t->east  = (bits & BIT_E) && c < cols - 1 ? &d->tiles[r * cols + c + 1]   : NULL;
            t->south = (bits & BIT_S) && r < rows - 1 ? &d->tiles[(r + 1) * cols + c] : NULL;
            t->west  = (bits & BIT_W) && c > 0        ? &d->tiles[r * cols + c - 1]   : NULL;
        }
    }

    if (!read_int(f, &h, "hospital count", path))
        goto fail;
    for (int i = 0; i < h; i++) {
        int r, c;
        if (!read_int(f, &r, "hospital row", path) || !read_int(f, &c, "hospital col", path))
            goto fail;
        if (r < 0 || r >= rows || c < 0 || c >= cols) {
            fprintf(stderr, "mission_load: %s: hospital outside the area\n", path);
            goto fail;
        }
        d->tiles[r * cols + c].is_hospital = 1;
    }

    if (!read_int(f, &v, "victim count", path) || v < 0)
        goto fail;
    if (v > 0) {
        d->victims = calloc((size_t)v, sizeof(Victim));
        if (d->victims == NULL) {
            fprintf(stderr, "mission_load: out of memory\n");
            goto fail;
        }
    }
    d->victim_count = v;
    for (int i = 0; i < v; i++) {
        int id, r, c, oxygen;
        if (!read_int(f, &id, "victim id", path) || !read_int(f, &r, "victim row", path) ||
            !read_int(f, &c, "victim col", path) || !read_int(f, &oxygen, "victim oxygen", path))
            goto fail;
        if (r < 0 || r >= rows || c < 0 || c >= cols || d->tiles[r * cols + c].victim != NULL) {
            fprintf(stderr, "mission_load: %s: invalid victim %d\n", path, id);
            goto fail;
        }
        d->victims[i].id = id;
        d->victims[i].oxygen = oxygen;
        d->tiles[r * cols + c].victim = &d->victims[i];
    }

    fclose(f);
    m->dock = &d->tiles[dr * cols + dc];
    m->rows = rows;
    m->cols = cols;
    return m;

fail:
    fclose(f);
    mission_free(m);
    return NULL;
}
