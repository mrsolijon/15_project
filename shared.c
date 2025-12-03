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
    return 1;
}

int update_record(const char *filename, int id, void *entity, size_t size, int id_offset) {
    // Avval o'rnini topamiz (Select dagi logicni qisqartirib ishlatamiz)
    create_index(filename, size, id_offset);
    char idx_filename[256];
    sprintf(idx_filename, "%s.idx", filename);
    FILE *idx_fp = fopen(idx_filename, "rb");
    if (!idx_fp) return 0;

    fseek(idx_fp, 0, SEEK_END);
    int count = ftell(idx_fp) / sizeof(IndexRecord);
    rewind(idx_fp);
    IndexRecord *indexes = malloc(sizeof(IndexRecord) * count);
    fread(indexes, sizeof(IndexRecord), count, idx_fp);
    fclose(idx_fp);

    int file_idx = -1;
    for (int i = 0; i < count; i++) {
        if (indexes[i].id == id) {
            file_idx = indexes[i].index;
            break;
        }
    }
    free(indexes);

    if (file_idx == -1) return 0;

    FILE *fp = fopen(filename, "r+b");  // Read/Write mode
    fseek(fp, file_idx * size, SEEK_SET);
    fwrite(entity, size, 1, fp);
    fclose(fp);
    return 1;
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