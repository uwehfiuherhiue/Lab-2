#ifndef MAP_H
#define MAP_H

typedef enum {
    DIR_UP,
    DIR_DOWN,
    DIR_LEFT,
    DIR_RIGHT,
    DIR_NONE
} Direction;

typedef struct Entity Entity;
typedef struct Player Player;

typedef struct Map {
    char **grid;
    char **traps;
    int width;
    int height;
    int floors_passed;
    Entity *entities;
    int entity_count;
} Map;

Map* generate_floor(int depth);
void free_map(Map* map);
void print_map(Map* map, int depth);
void print_hud(Map* map, int depth);
void update_monsters(Map *map, Player *player);

void monster_attack(Player *player, Entity *e);
int player_attack(Player *player, Entity *e);
void player_move(Map *map, Player *player, int dx, int dy);
void spawn_monster(Map *map, int x, int y, int depth);

#endif