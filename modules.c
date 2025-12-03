#include "database.h"

void print_all_modules() {
    FILE *fp = fopen(DB_MODULES, "rb");
    if (!fp) {
        printf("Error opening Modules DB\n");
        return;
    }
    Modules m;
    printf("\n--- MODULES ---\nID | Name | Lvl | Cell | Del\n");
    while (fread(&m, sizeof(Modules), 1, fp)) {
        printf("%d | %s | %d | %d | %d\n", m.id, m.name, m.level, m.cell, m.deletion_flag);
    }
    fclose(fp);
}

Modules *get_module(int id) {
    // offset 0, chunki id birinchi maydon
    return (Modules *)select_record(DB_MODULES, id, sizeof(Modules), 0);
}

int insert_module(Modules *m) { return insert_record(DB_MODULES, m, sizeof(Modules)); }

int update_module(int id, Modules *m) { return update_record(DB_MODULES, id, m, sizeof(Modules), 0); }