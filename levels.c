#include "database.h"

void print_levels() {
    FILE *fp = fopen(DB_LEVELS, "rb");
    if (!fp) {
        printf("Error opening Levels DB\n");
        return;
    }
    Levels l;
    printf("\n--- LEVELS ---\nLvl | Cells | Prot\n");
    while (fread(&l, sizeof(Levels), 1, fp)) {
        printf("%d | %d | %d\n", l.level_id, l.cell_count, l.protection_flag);
    }
    fclose(fp);
}

Levels *get_level(int id) { return (Levels *)select_record(DB_LEVELS, id, sizeof(Levels), 0); }

int update_level(int id, Levels *l) { return update_record(DB_LEVELS, id, l, sizeof(Levels), 0); }