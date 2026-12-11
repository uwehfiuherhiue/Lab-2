#ifndef ENTITY_H
#define ENTITY_H

#define MAX_ENTITIES 100

typedef enum {
    ENT_TREE,
    ENT_ROCK,
    ENT_HEAL,
    ENT_MONSTER
} EntityType;

struct Entity {
    EntityType type;
    int x, y;
    int hp;
    int max_hp;
    int attack;
    int defense;
    int drop_item_id;
};

#endif