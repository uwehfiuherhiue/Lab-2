#include <stdio.h>
#include <stdlib.h>
#include "map.h"
#include "player.h"
#include "time_system.h"
#include "entity.h"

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

    // 1. Создаем стены по краям и расставляем хрупкий пол (ловушки)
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

    // 2. Ставим игрока
    int px, py;
    do { px = 1 + rand() % (map->width - 2); py = 1 + rand() % (map->height - 2); } while (map->grid[py][px] != '.');
    player->x = px; player->y = py; map->grid[py][px] = '@';
    
    // 3. Ставим лестницу вниз
    int dx, dy;
    do { dx = 1 + rand() % (map->width - 2); dy = 1 + rand() % (map->height - 2); } while (map->grid[dy][dx] != '.');
    map->grid[dy][dx] = 'D';
    
    // 4. Ставим лестницу вверх (если это не первый этаж)
    if (depth > 1) {
        int ux, uy;
        do { ux = 1 + rand() % (map->width - 2); uy = 1 + rand() % (map->height - 2); } while (map->grid[uy][ux] != '.' || (abs(ux-px)<3 && abs(uy-py)<3));
        map->grid[uy][ux] = 'U';
    }

    // 5. Генерация сущностей (деревья, камни, монстры) — ТЕПЕРЬ ВСЕ ОНИ ЗДЕСЬ!
    map->entity_count = (map->width * map->height) / 10;
    if (map->entity_count > MAX_ENTITIES) map->entity_count = MAX_ENTITIES;
    map->entities = (Entity*)malloc(map->entity_count * sizeof(Entity));

    for (int i = 0; i < map->entity_count; i++) {
        int ex, ey;
        do { 
            ex = 1 + rand() % (map->width - 2); 
            ey = 1 + rand() % (map->height - 2); 
        } while (map->grid[ey][ex] != '.');

        map->entities[i].x = ex;
        map->entities[i].y = ey;

        int type_rand = rand() % 100;
        if (type_rand < 50) {
            map->entities[i].type = ENT_TREE;
            map->entities[i].hp = 10 * depth;
            map->entities[i].defense = 0;
            map->entities[i].drop_item_id = 1; // 1 = Дерево
            map->grid[ey][ex] = 'T';
        } else if (type_rand < 80) {
            map->entities[i].type = ENT_ROCK;
            map->entities[i].hp = 15 * depth;
            map->entities[i].defense = 2;
            map->entities[i].drop_item_id = 2; // 2 = Камень
            map->grid[ey][ex] = 'R';
        } else if (type_rand < 90) {
            map->entities[i].type = ENT_HEAL;
            map->entities[i].hp = 1;
            map->grid[ey][ex] = '+';
        } else {
            map->entities[i].type = ENT_MONSTER;
            map->entities[i].hp = 20 + (depth * 5);
            map->entities[i].attack = 3 + depth;
            map->entities[i].defense = 1 + (depth / 2);
            map->grid[ey][ex] = 'M';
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

                if (nx == player->x && ny == player->y) {
                    int dmg = e->attack - (player->defense / 2);
                    if (dmg < 1) dmg = 1;
                    player->hp -= dmg;
                    printf("\n[СОБЫТИЕ] Монстр напал! -%d HP\n", dmg);
                } else if (map->grid[ny][nx] == '.') {
                    map->grid[e->y][e->x] = '.';
                    e->x = nx; e->y = ny;
                    map->grid[ny][nx] = 'M';
                }
            }
        }
    }
}