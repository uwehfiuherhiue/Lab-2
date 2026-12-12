#include <stdio.h>
#include <stdlib.h>
#include "map.h"
#include "player.h"
#include "time_system.h"
#include "entity.h"

void spawn_monster(Map *map, int x, int y, int depth);

void monster_attack(Player *player, Entity *e) {
    int dmg = e->attack - (player->defense / 2);
    if (dmg < 1) dmg = 1;
    player->hp -= dmg;
    printf("\n[СОБЫТИЕ] Монстр напал! -%d HP\n", dmg);
}

int player_attack(Player *player, Entity *e) {
    int dmg_to_enemy = player->attack - e->defense; 
    if (dmg_to_enemy < 1) dmg_to_enemy = 1;
    
    e->hp -= dmg_to_enemy;
    printf("\n[БОЙ] Вы ударили монстра на %d урона! (Осталось %d HP)\n", dmg_to_enemy, e->hp);

    if (e->hp <= 0) {
        printf("[БОЙ] Вы убили монстра!\n");
        return 1; 
    }
    
    monster_attack(player, e); 
    return 0; 
}

void player_move(Map *map, Player *player, int dx, int dy) {
    int nx = player->x + dx;
    int ny = player->y + dy;
    if (nx < 0 || nx >= map->width || ny < 0 || ny >= map->height) return;

    if (map->grid[ny][nx] == '#') {
        printf("Там стена!\n");
        return;
    }

    for (int i = 0; i < map->entity_count; i++) {
        Entity *e = &map->entities[i];
        if (e->type == ENT_MONSTER && e->hp > 0 && e->x == nx && e->y == ny) {
            int is_dead = player_attack(player, e);
            if (is_dead) {
                map->grid[ny][nx] = '.';
                map->grid[player->y][player->x] = '.';
                player->x = nx; player->y = ny;
                map->grid[ny][nx] = '@';
            }
            return;
        }
    }

    if (map->grid[ny][nx] == '.' || map->grid[ny][nx] == 'D' || map->grid[ny][nx] == 'U' || map->grid[ny][nx] == '+') {
        map->grid[player->y][player->x] = '.';
        player->x = nx; player->y = ny;
        map->grid[ny][nx] = '@';
    } else {
        printf("Туда нельзя идти.\n");
    }
}

Map* generate_floor(int depth) {
    Map *map = (Map*)malloc(sizeof(Map));
    if (!map) return NULL;
    
    map->width = 5 + rand() % 26;
    map->height = 5 + rand() % 26;
    map->floors_passed = depth;
    map->grid = (char**)malloc(map->height * sizeof(char*));
    map->traps = (char**)malloc(map->height * sizeof(char*));
    
    for (int i = 0; i < map->height; i++) {
        map->grid[i] = (char*)malloc(map->width * sizeof(char));
        map->traps[i] = (char*)malloc(map->width * sizeof(char));
    }

    for (int y = 0; y < map->height; y++) {
        for (int x = 0; x < map->width; x++) {
            if (y == 0 || y == map->height-1 || x == 0 || x == map->width-1) {
                map->grid[y][x] = '#'; 
                map->traps[y][x] = '.';
            } else {
                map->grid[y][x] = '.'; 
                map->traps[y][x] = (rand() % 100 < 10) ? 'T' : '.'; 
            }
        }
    }

    int px, py;
    do { px = 1 + rand() % (map->width - 2); py = 1 + rand() % (map->height - 2); } while (map->grid[py][px] != '.');
    player->x = px; player->y = py; map->grid[py][px] = '@';
    
    int dx, dy;
    do { dx = 1 + rand() % (map->width - 2); dy = 1 + rand() % (map->height - 2); } while (map->grid[dy][dx] != '.');
    map->grid[dy][dx] = 'D';
    
    if (depth > 1) {
        int ux, uy;
        do { ux = 1 + rand() % (map->width - 2); uy = 1 + rand() % (map->height - 2); } while (map->grid[uy][ux] != '.' || (abs(ux-px)<3 && abs(uy-py)<3));
        map->grid[uy][ux] = 'U';
    }

    int target_entities = (map->width * map->height) / 10;
    if (target_entities > MAX_ENTITIES) target_entities = MAX_ENTITIES;
    
    map->entities = (Entity*)malloc(MAX_ENTITIES * sizeof(Entity));
    map->entity_count = 0;

    for (int i = 0; i < target_entities; i++) {
        int ex, ey;
        do { 
            ex = 1 + rand() % (map->width - 2); 
            ey = 1 + rand() % (map->height - 2); 
        } while (map->grid[ey][ex] != '.');

        int type_rand = rand() % 100;
        if (type_rand < 50) {
            map->entities[map->entity_count].x = ex;
            map->entities[map->entity_count].y = ey;
            map->entities[map->entity_count].type = ENT_TREE;
            map->entities[map->entity_count].hp = 10 * depth;
            map->entities[map->entity_count].defense = 0;
            map->entities[map->entity_count].drop_item_id = 1;
            map->grid[ey][ex] = 'T';
            map->entity_count++;
        } else if (type_rand < 80) {
            map->entities[map->entity_count].x = ex;
            map->entities[map->entity_count].y = ey;
            map->entities[map->entity_count].type = ENT_ROCK;
            map->entities[map->entity_count].hp = 15 * depth;
            map->entities[map->entity_count].defense = 2;
            map->entities[map->entity_count].drop_item_id = 2;
            map->grid[ey][ex] = 'R';
            map->entity_count++;
        } else if (type_rand < 90) {
            map->entities[map->entity_count].x = ex;
            map->entities[map->entity_count].y = ey;
            map->entities[map->entity_count].type = ENT_HEAL;
            map->entities[map->entity_count].hp = 1;
            map->grid[ey][ex] = '+';
            map->entity_count++;
        } else {
            spawn_monster(map, ex, ey, depth);
        }
    }

    return map;
}

void free_map(Map* map) {
    if (!map) return;
    for (int i = 0; i < map->height; i++) { 
        free(map->grid[i]); 
        free(map->traps[i]); 
    }
    free(map->grid); 
    free(map->traps); 
    free(map->entities); 
    free(map);
}

void print_map(Map* map, int depth) {
    printf("\n=== Глубина %d ===\n", depth);
    for (int y = 0; y < map->height; y++) {
        for (int x = 0; x < map->width; x++) printf("%c ", map->grid[y][x]);
        printf("\n");
    }
}

void print_hud(Map* map, int depth) {
    (void)map;
    printf("HP: %d/%d | Выносливость: %d/%d | Золото: %d | Этаж: %d | Время: %02d:00\n",
           player->hp, player->max_hp, player->stamina, player->max_stamina, player->gold, depth, current_hour);
}

void update_monsters(Map *map, Player *player) {
    for (int i = 0; i < map->entity_count; i++) {
        Entity *e = &map->entities[i];
        if (e->type == ENT_MONSTER && e->hp > 0) {
            if (rand() % 100 < 50) {
                int dir = rand() % 4;
                int nx = e->x, ny = e->y;
                if (dir == 0) ny--; if (dir == 1) ny++;
                if (dir == 2) nx--; if (dir == 3) nx++;

                if (nx < 0 || nx >= map->width || ny < 0 || ny >= map->height) continue;

                if (nx == player->x && ny == player->y) {
                    monster_attack(player, e);
                } else if (map->grid[ny][nx] == '.') {
                    map->grid[e->y][e->x] = '.';
                    e->x = nx; e->y = ny;
                    map->grid[ny][nx] = 'M';
                }
            }
        }
    }
}