#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include "adventure.h"
#include "map.h"
#include "player.h"
#include "time_system.h"
#include "entity.h"

#define GOLD_MULTIPLIER 10

static int session_monsters = 0;
static int session_resources = 0;

static void write_adventure_log(int depth) {
    FILE *f = fopen("diary.txt", "a");
    if (f) {
        fprintf(f, "\n=== Отчет о походе ===\n");
        fprintf(f, "День: %d, Этаж: %d\n", current_day, depth);
        fprintf(f, "Убито монстров: %d\n", session_monsters);
        fprintf(f, "Добыто ресурсов: %d\n\n", session_resources);
        fclose(f);
        printf("Отчет о походе записан в diary.txt\n");
    }
}

static void emergency_evacuation(int depth) {
    player->stamina = 0; // Фикс отрицательной выносливости
    int lost = player->gold / 2;
    player->gold -= lost;
    printf("\n=== ЭВАКУАЦИЯ ===\nГерой упал без сил! Спасатели забрали %d золота.\n", lost);
    write_adventure_log(depth);
}

static int check_emergency(int depth) {
    if (player->stamina <= 0) { emergency_evacuation(depth); return 1; }
    if (is_night_02()) { printf("\n02:00 — пора спать!\n"); emergency_evacuation(depth); return 1; }
    return 0;
}

static Direction get_direction(char input) {
    switch (toupper(input)) {
        case 'W': return DIR_UP;
        case 'S': return DIR_DOWN;
        case 'A': return DIR_LEFT;
        case 'D': return DIR_RIGHT;
        default:  return DIR_NONE;
    }
}

void start_adventure(void) {
    if (player == NULL) { printf("Сначала создайте персонажа!\n"); return; }
    if (player->stamina <= 0) { printf("Нет сил!\n"); return; }
    if (is_night_02()) { printf("02:00 — спать!\n"); return; }
    
    session_monsters = 0;
    session_resources = 0;
    
    int depth = 1;
    Map* map = generate_floor(depth);
    if (!map) return;
    
    printf("\nВы в приключении! Глубина: %d\n", depth);
    char input[10];
    
    while (1) {
        print_map(map, depth);
        print_hud(map, depth);
        printf("Ход (W/A/S/D или Q): ");
        if (scanf("%9s", input) != 1) break;
        
        char cmd = toupper(input[0]);
        
        if (cmd == 'Q') {
            if (map->grid[player->y][player->x] == 'U') { 
                printf("Вы выбрались!\n"); 
                write_adventure_log(depth);
                free_map(map); 
                return; 
            }
            else { printf("Выход только на U!\n"); continue; }
        }
        
        Direction dir = get_direction(cmd);
        if (dir == DIR_NONE) { printf("Неверная команда.\n"); continue; }
        
        int old_x = player->x, old_y = player->y;
        int next_x = old_x, next_y = old_y;
        
        if (dir == DIR_UP)    next_y--;
        if (dir == DIR_DOWN)  next_y++;
        if (dir == DIR_LEFT)  next_x--;
        if (dir == DIR_RIGHT) next_x++;
        
        char target = map->grid[next_y][next_x];
        
        if (target == '#') { 
            printf("Это стена. Туда нельзя.\n"); 
            continue; 
        }
        
        if (target == 'T' || target == 'R' || target == 'M') {
            player->stamina -= 2;
            
            Entity *e = NULL;
            for (int i = 0; i < map->entity_count; i++) {
                if (map->entities[i].x == next_x && map->entities[i].y == next_y && map->entities[i].hp > 0) {
                    e = &map->entities[i];
                    break;
                }
            }

            if (e != NULL) {
                int dmg = player->attack - (e->defense / 2);
                if (dmg < 1) dmg = 1;
                e->hp -= dmg;
                if (e->hp < 0) e->hp = 0;

                if (e->type == ENT_MONSTER) {
                    printf("\n[БОЙ] Вы ударили монстра на %d урона! (Осталось %d HP)\n", dmg, e->hp);
                    if (e->hp <= 0) {
                        printf("Вы победили монстра! +15 золота.\n");
                        player->gold += 15;
                        session_monsters++;
                        
                        if (rand() % 100 < 40) {
                            int added = 0;
                            for (int i = 0; i < INVENTORY_SIZE; i++) {
                                if (player->inventory[i] == 0) {
                                    player->inventory[i] = 3;
                                    printf("Трофей! В рюкзак добавлено: %s\n", item_names[3]);
                                    added = 1;
                                    break;
                                }
                            }
                            if (!added) printf("Рюкзак полон, трофей потерян.\n");
                        }
                        map->grid[next_y][next_x] = '.';
                    }
                } else {
                    printf("\n[ДОБЫЧА] Вы ударили объект на %d урона! (Осталось %d HP)\n", dmg, e->hp);
                    if (e->hp <= 0) {
                        int added = 0;
                        for (int i = 0; i < INVENTORY_SIZE; i++) {
                            if (player->inventory[i] == 0) {
                                player->inventory[i] = e->drop_item_id;
                                printf("Вы добыли: %s! Добавлено в слот %d.\n", item_names[e->drop_item_id], i);
                                added = 1;
                                session_resources++;
                                break;
                            }
                        }
                        if (!added) printf("Рюкзак полон! Ресурс потерян.\n");
                        map->grid[next_y][next_x] = '.';
                    }
                }
            }
            
            if (check_emergency(depth)) { free_map(map); return; }
            update_monsters(map, player);
            if (player->hp <= 0) { emergency_evacuation(depth); free_map(map); return; }
            continue;
        }
        
        if (target == '+') {
            player->stamina -= 1;
            player->hp += 20; 
            if (player->hp > player->max_hp) player->hp = player->max_hp;
            player->stamina += 20;
            if (player->stamina > player->max_stamina) player->stamina = player->max_stamina;
            
            printf("\nВы съели ягоду! Восстановлено здоровье и силы.\n");
            map->grid[next_y][next_x] = '.';
            
            map->grid[old_y][old_x] = (map->traps[old_y][old_x] == 'T') ? ',' : '.';
            player->x = next_x; player->y = next_y;
            map->grid[next_y][next_x] = '@';
            
            update_monsters(map, player);
            if (player->hp <= 0) { emergency_evacuation(depth); free_map(map); return; }
            continue;
        }
        
        if (target == 'D') {
            free_map(map); depth++;
            player->stamina -= 5; current_hour = (current_hour + 1) % 24; if (current_hour == 0) current_day++;
            player->gold += GOLD_MULTIPLIER * depth;
            if (check_emergency(depth)) return;
            map = generate_floor(depth); if (!map) return;
            update_monsters(map, player);
            if (player->hp <= 0) { emergency_evacuation(depth); free_map(map); return; }
            continue;
        }
        
        if (target == 'U') {
            free_map(map); depth--; if (depth < 1) depth = 1;
            map = generate_floor(depth); if (!map) return;
            update_monsters(map, player);
            if (player->hp <= 0) { emergency_evacuation(depth); free_map(map); return; }
            continue;
        }

        if (map->traps[next_y][next_x] == 'T') {
            if (map->grid[next_y][next_x] == '.' || map->grid[next_y][next_x] == '@') {
                map->grid[old_y][old_x] = (map->traps[old_y][old_x] == 'T') ? ',' : '.';
                player->x = next_x; player->y = next_y;
                map->grid[next_y][next_x] = '@';
                player->stamina -= 1;
                printf("\nСкрипучий пол!\n");
                if (check_emergency(depth)) { free_map(map); return; }
                update_monsters(map, player);
                if (player->hp <= 0) { emergency_evacuation(depth); free_map(map); return; }
                continue;
            } else if (map->grid[next_y][next_x] == ',') {
                if (rand() % 100 < 50) {
                    printf("\nПрошли дальше.\n");
                    map->grid[old_y][old_x] = (map->traps[old_y][old_x] == 'T') ? ',' : '.';
                    player->x = next_x; player->y = next_y;
                    map->grid[next_y][next_x] = '@';
                    player->stamina -= 1;
                    if (check_emergency(depth)) { free_map(map); return; }
                } else {
                    printf("\nПол проломился!\n");
                    free_map(map); depth++;
                    player->stamina -= 5; current_hour = (current_hour + 1) % 24; if (current_hour == 0) current_day++;
                    player->gold += GOLD_MULTIPLIER * depth;
                    if (check_emergency(depth)) return;
                    map = generate_floor(depth); if (!map) return;
                }
                update_monsters(map, player);
                if (player->hp <= 0) { emergency_evacuation(depth); free_map(map); return; }
                continue;
            }
        } else {
            if (target != 'U') map->grid[old_y][old_x] = (map->traps[old_y][old_x] == 'T') ? ',' : '.';
            player->x = next_x; player->y = next_y;
            map->grid[next_y][next_x] = '@';
            player->stamina -= 1;
            if (check_emergency(depth)) { free_map(map); return; }
            
            update_monsters(map, player);
            if (player->hp <= 0) { emergency_evacuation(depth); free_map(map); return; }
        }
    }
    free_map(map);
}