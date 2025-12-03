#ifndef DATABASE_H
#define DATABASE_H
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
// Yo'llar (build papkasidan chiqib materialsga kirish uchun)
#define DB_MODULES "../materials/master_modules.db"
#define DB_LEVELS "../materials/master_levels.db"
#define DB_STATUS "../materials/master_status_events.db"
// --- STRUKTURALAR ---
typedef struct {
    int id;
    char name[30];
    int level;
    int cell;
    int deletion_flag;
} Modules;
typedef struct {
    int level_id;
    int cell_count;
    int protection_flag;
} Levels;
typedef struct {
    int event_id;
    int module_id;
    int new_status;
    char date[11];
    char time[9];
} StatusEvents;
// --- SHARED.C (Umumiy funksiyalar) ---
void *select_record(const char *filename, int id, size_t size, int id_offset);
int insert_record(const char *filename, void *entity, size_t size);
int update_record(const char *filename, int id, void *entity, size_t size, int id_offset);
void create_index(const char *filename, size_t size, int id_offset);
void get_current_date(char *buffer);
void get_current_time(char *buffer);
int delete_record(const char *filename, int id, size_t size, int id_offset);
Modules **get_active_modules(int *count);
Modules **get_modules_at_level(int level, int *count);
void free_modules_array(Modules **mods, int count);  // Memory free uchun
void update_index(const char *filename, size_t size, int id_offset);
// --- MODULES.C (Modules jadvali uchun maxsus) ---
void print_all_modules();
Modules *get_module(int id);
int insert_module(Modules *m);
int update_module(int id, Modules *m);
// --- LEVELS.C (Levels jadvali uchun maxsus) ---
void print_levels();
Levels *get_level(int id);
int update_level(int id, Levels *l);
// --- STATUS_EVENTS.C (Logs uchun maxsus) ---
void print_status_events();  // Debug uchun
int add_status_event(int module_id, int status, int *event_counter);
int get_max_event_id();
#endif