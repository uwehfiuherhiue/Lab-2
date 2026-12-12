#include <stdio.h>
#include <stdlib.h>
#include "entity.h"
#include "map.h"

void spawn_monster(Map *map, int x, int y, int depth) {
    if (map->entity_count >= MAX_ENTITIES) return;

    Entity *e = &map->entities[map->entity_count];
    e->x = x;
    e->y = y;
    e->type = ENT_MONSTER;
    e->hp = 20 + (depth * 5);
    e->attack = 3 + depth;
    e->defense = 1 + (depth / 2);
    e->drop_item_id = 0;

    map->grid[y][x] = 'M';
    map->entity_count++;
}