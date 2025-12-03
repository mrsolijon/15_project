#include "database.h"

void neutralize_ai() {
    printf("Initializing AI neutralization protocols...\n");

    // 1. Qo'shimcha modullarni topish va o'chirish
    FILE *fp = fopen(DB_MODULES, "rb");
    if (!fp) {
        printf("Error reading DB\n");
        return;
    }

    fseek(fp, 0, SEEK_END);
    int count = ftell(fp) / sizeof(Modules);
    rewind(fp);

    Modules *mods = malloc(sizeof(Modules) * count);
    fread(mods, sizeof(Modules), count, fp);
    fclose(fp);

    int event_counter = get_max_event_id();

    for (int i = 0; i < count; i++) {
        if (mods[i].id != 0 && mods[i].deletion_flag == 0) {
            // Status update (0) - Using status_events.c
            add_status_event(mods[i].id, 0, &event_counter);

            // Soft delete - Using modules.c
            mods[i].deletion_flag = 1;
            update_module(mods[i].id, &mods[i]);
            printf("Module %s disabled and deleted.\n", mods[i].name);
        }
    }

    // 2. Main modul himoyasi (0 -> 1 -> 20)
    int main_statuses[] = {0, 1, 20};
    for (int k = 0; k < 3; k++) {
        add_status_event(0, main_statuses[k], &event_counter);
    }

    // 3. Ko'chirish
    Modules *main_mod = get_module(0);
    if (main_mod) {
        main_mod->level = 1;
        main_mod->cell = 1;
        update_module(0, main_mod);
        free(main_mod);
    }

    // 4. Level himoyasi
    Levels *lvl1 = get_level(1);
    if (lvl1) {
        lvl1->protection_flag = 1;
        update_level(1, lvl1);
        free(lvl1);
    }

    free(mods);
    printf("AI Neutralization Complete.\n");
}

void verify_result() {
    printf("\nVERIFICATION:\n");
    Modules *m = get_module(0);

    if (m && m->level == 1 && m->cell == 1) {
        printf("SUCCESS: Main Module is at Level 1, Cell 1.\n");
    } else {
        printf("FAIL: Main Module location incorrect.\n");
    }
    if (m) free(m);

    // Aggregation check manually here or add to modules.c
    FILE *fp = fopen(DB_MODULES, "rb");
    if (!fp) return;
    Modules temp;
    while (fread(&temp, sizeof(Modules), 1, fp)) {
        if (temp.level == 1 && temp.deletion_flag == 0) {
            printf("Active on Level 1: ID %d (%s)\n", temp.id, temp.name);
        }
    }
    fclose(fp);
}

int main() {
    int choice;
    while (1) {
        printf("\n=== J00RU DBMS CONTROL ===\n");
        printf("1. Show Modules\n");
        printf("2. Show Levels\n");
        printf("3. EXECUTE AI NEUTRALIZATION\n");
        printf("4. Verify Result\n");
        printf("0. Exit\n");
        printf("Choice: ");
        if (scanf("%d", &choice) != 1) break;

        switch (choice) {
            case 1:
                print_all_modules();
                break;
            case 2:
                print_levels();
                break;
            case 3:
                neutralize_ai();
                break;
            case 4:
                verify_result();
                break;
            case 0:
                return 0;
            default:
                printf("Unknown command\n");
        }
    }
    return 0;
}