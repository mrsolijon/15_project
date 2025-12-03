#include <unistd.h>

#include "database.h"
// Index strukturasi
typedef struct {
    int id;
    int index;  // Fayldagi o'rni (index raqami, bayt offset emas)
} IndexRecord;
// Index fayl yaratish va saralash
void create_index(const char *filename, size_t size, int id_offset) {
    FILE *fp = fopen(filename, "rb");
    if (!fp) return;
    // Fayl hajmini aniqlash
    fseek(fp, 0, SEEK_END);
    long filesize = ftell(fp);
    int count = filesize / size;
    rewind(fp);
    IndexRecord *indexes = malloc(sizeof(IndexRecord) * count);
    // Har bir yozuvni o'qib, ID sini olamiz
    void *buffer = malloc(size);
    for (int i = 0; i < count; i++) {
        fread(buffer, size, 1, fp);
        // id_offset orqali struct ichidagi ID joylashuvini topamiz
        indexes[i].id = *(int *)((char *)buffer + id_offset);
        indexes[i].index = i;
    }
    free(buffer);
    fclose(fp);
    // Saralash (Bubble sort - oddiylik uchun)
    for (int i = 0; i < count - 1; i++) {
        for (int j = 0; j < count - i - 1; j++) {
            if (indexes[j].id > indexes[j + 1].id) {
                IndexRecord temp = indexes[j];
                indexes[j] = indexes[j + 1];
                indexes[j + 1] = temp;
            }
        }
    }
    // Index faylga yozish
    char idx_filename[256];
    sprintf(idx_filename, "%s.idx", filename);
    FILE *idx_fp = fopen(idx_filename, "wb");
    fwrite(indexes, sizeof(IndexRecord), count, idx_fp);
    fclose(idx_fp);
    free(indexes);
}
// Select with Binary Search (Quest 2)
void *select_record(const char *filename, int id, size_t size, int id_offset) {
    // Avval indeksni yangilaymiz
    create_index(filename, size, id_offset);
    char idx_filename[256];
    sprintf(idx_filename, "%s.idx", filename);
    FILE *idx_fp = fopen(idx_filename, "rb");
    if (!idx_fp) return NULL;
    fseek(idx_fp, 0, SEEK_END);
    int count = ftell(idx_fp) / sizeof(IndexRecord);
    rewind(idx_fp);
    IndexRecord *indexes = malloc(sizeof(IndexRecord) * count);
    if (!indexes) {
        fclose(idx_fp);
        return NULL;
    }
    fread(indexes, sizeof(IndexRecord), count, idx_fp);
    fclose(idx_fp);
    // Binary search
    int left = 0, right = count - 1;
    int found_index = -1;
    while (left <= right) {
        int mid = left + (right - left) / 2;
        if (indexes[mid].id == id) {
            found_index = indexes[mid].index;
            break;
        }
        if (indexes[mid].id < id)
            left = mid + 1;
        else
            right = mid - 1;
    }
    free(indexes);
    if (found_index == -1) return NULL;
    // Asl fayldan o'qish
    FILE *fp = fopen(filename, "rb");
    void *record = malloc(size);
    fseek(fp, found_index * size, SEEK_SET);
    fread(record, size, 1, fp);
    fclose(fp);
    return record;
}
int insert_record(const char *filename, void *entity, size_t size) {
    FILE *fp = fopen(filename, "ab");  // Append mode
    if (!fp) return 0;
    fwrite(entity, size, 1, fp);
    fclose(fp);
    update_index(filename, size, 0);  // Assuming id_offset=0 for most
    return 1;
}
int update_record(const char *filename, int id, void *entity, size_t size, int id_offset) {
    create_index(filename, size, id_offset);
    char idx_filename[256];
    sprintf(idx_filename, "%s.idx", filename);
    FILE *idx_fp = fopen(idx_filename, "rb");
    if (!idx_fp) return 0;
    fseek(idx_fp, 0, SEEK_END);
    int count = ftell(idx_fp) / sizeof(IndexRecord);
    rewind(idx_fp);
    IndexRecord *indexes = malloc(sizeof(IndexRecord) * count);
    if (!indexes) {
        fclose(idx_fp);
        return 0;
    }
    fread(indexes, sizeof(IndexRecord), count, idx_fp);
    fclose(idx_fp);
    int file_idx = -1;
    int left = 0, right = count - 1;
    while (left <= right) {
        int mid = left + (right - left) / 2;
        if (indexes[mid].id == id) {
            file_idx = indexes[mid].index;
            break;
        }
        if (indexes[mid].id < id)
            left = mid + 1;
        else
            right = mid - 1;
    }
    free(indexes);
    if (file_idx == -1) return 0;
    FILE *fp = fopen(filename, "r+b");
    if (!fp) return 0;
    fseek(fp, file_idx * size, SEEK_SET);
    fwrite(entity, size, 1, fp);
    fclose(fp);
    update_index(filename, size, id_offset);
    return 1;
}
int delete_record(const char *filename, int id, size_t size, int id_offset) {
    // Indeks orqali o'rnini topamiz (update dagi kabi, ammo binary search bilan)
    create_index(filename, size, id_offset);  // Hozircha qayta yaratamiz, keyinroq yangilashni qo'shamiz
    char idx_filename[256];
    sprintf(idx_filename, "%s.idx", filename);
    FILE *idx_fp = fopen(idx_filename, "rb");
    if (!idx_fp) return 0;
    fseek(idx_fp, 0, SEEK_END);
    int count = ftell(idx_fp) / sizeof(IndexRecord);
    rewind(idx_fp);
    IndexRecord *indexes = malloc(sizeof(IndexRecord) * count);
    if (!indexes) {
        fclose(idx_fp);
        return 0;
    }
    fread(indexes, sizeof(IndexRecord), count, idx_fp);
    fclose(idx_fp);
    int file_idx = -1;
    int left = 0, right = count - 1;
    while (left <= right) {
        int mid = left + (right - left) / 2;
        if (indexes[mid].id == id) {
            file_idx = indexes[mid].index;
            break;
        }
        if (indexes[mid].id < id)
            left = mid + 1;
        else
            right = mid - 1;
    }
    free(indexes);
    if (file_idx == -1) return 0;
    // Fayldan o'chirish: Butun faylni o'qib, shift qilamiz
    FILE *fp = fopen(filename, "rb+");
    if (!fp) return 0;
    fseek(fp, 0, SEEK_END);
    long filesize = ftell(fp);
    int total_records = filesize / size;
    void *buffer = malloc(size * (total_records - file_idx - 1));
    if (!buffer) {
        fclose(fp);
        return 0;
    }
    fseek(fp, (file_idx + 1) * size, SEEK_SET);
    fread(buffer, size, total_records - file_idx - 1, fp);
    fseek(fp, file_idx * size, SEEK_SET);
    fwrite(buffer, size, total_records - file_idx - 1, fp);
    ftruncate(fileno(fp), filesize - size);  // Fayl oxirini qisqartirish (unistd.h ni include qiling)
    free(buffer);
    fclose(fp);
    update_index(filename, size, id_offset);
    return 1;
}
Modules **get_active_modules(int *count) {
    FILE *fp = fopen(DB_MODULES, "rb");
    if (!fp) {
        *count = 0;
        return NULL;
    }
    fseek(fp, 0, SEEK_END);
    int total = ftell(fp) / sizeof(Modules);
    rewind(fp);
    Modules *all = malloc(sizeof(Modules) * total);
    if (!all) {
        fclose(fp);
        *count = 0;
        return NULL;
    }
    fread(all, sizeof(Modules), total, fp);
    fclose(fp);
    Modules **active = malloc(sizeof(Modules *) * total);
    if (!active) {
        free(all);
        *count = 0;
        return NULL;
    }
    *count = 0;
    for (int i = 0; i < total; i++) {
        if (all[i].deletion_flag == 0) {
            active[*count] = malloc(sizeof(Modules));
            if (!active[*count]) {
                // Cleanup previous
                for (int j = 0; j < *count; j++) free(active[j]);
                free(active);
                free(all);
                *count = 0;
                return NULL;
            }
            memcpy(active[*count], &all[i], sizeof(Modules));
            (*count)++;
        }
    }
    free(all);
    return active;
}
Modules **get_modules_at_level(int level, int *count) {
    // get_active_modules ga o'xshash, ammo level bo'yicha filter
    FILE *fp = fopen(DB_MODULES, "rb");
    if (!fp) {
        *count = 0;
        return NULL;
    }
    fseek(fp, 0, SEEK_END);
    int total = ftell(fp) / sizeof(Modules);
    rewind(fp);
    Modules *all = malloc(sizeof(Modules) * total);
    if (!all) {
        fclose(fp);
        *count = 0;
        return NULL;
    }
    fread(all, sizeof(Modules), total, fp);
    fclose(fp);
    Modules **result = malloc(sizeof(Modules *) * total);
    if (!result) {
        free(all);
        *count = 0;
        return NULL;
    }
    *count = 0;
    for (int i = 0; i < total; i++) {
        if (all[i].level == level) {
            result[*count] = malloc(sizeof(Modules));
            if (!result[*count]) {
                // Cleanup
                for (int j = 0; j < *count; j++) free(result[j]);
                free(result);
                free(all);
                *count = 0;
                return NULL;
            }
            memcpy(result[*count], &all[i], sizeof(Modules));
            (*count)++;
        }
    }
    free(all);
    return result;
}
void free_modules_array(Modules **mods, int count) {
    for (int i = 0; i < count; i++) free(mods[i]);
    free(mods);
}
void update_index(const char *filename, size_t size, int id_offset) {
    // Hozirgi indeksni o'qib, qayta saralab yozish (oddiy yangilash)
    create_index(filename, size, id_offset);  // Hozircha shunday saqlaymiz, keyinroq takomillashtirish mumkin
}
// Helper time functions
void get_current_date(char *buffer) {
    time_t t = time(NULL);
    struct tm tm = *localtime(&t);
    sprintf(buffer, "%02d.%02d.%04d", tm.tm_mday, tm.tm_mon + 1, tm.tm_year + 1900);
}
void get_current_time(char *buffer) {
    time_t t = time(NULL);
    struct tm tm = *localtime(&t);
    sprintf(buffer, "%02d:%02d:%02d", tm.tm_hour, tm.tm_min, tm.tm_sec);
}