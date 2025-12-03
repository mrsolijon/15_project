#include "database.h"
int get_max_event_id() {
    FILE *fp = fopen(DB_STATUS, "rb");
    if (!fp) return 0;
    fseek(fp, 0, SEEK_END);
    int count = ftell(fp) / sizeof(StatusEvents);
    fclose(fp);
    return count;
}
int add_status_event(int module_id, int status, int *event_counter) {
    StatusEvents se;
    se.event_id = (*event_counter)++;
    se.module_id = module_id;
    se.new_status = status;
    get_current_date(se.date);
    get_current_time(se.time);
    return insert_record(DB_STATUS, &se, sizeof(StatusEvents));
}
void print_status_events() {
    FILE *fp = fopen(DB_STATUS, "rb");
    if (!fp) {
        printf("Error opening Status DB\n");
        return;
    }
    StatusEvents se;
    printf("\n--- STATUS EVENTS ---\nID | Mod ID | Status | Date | Time\n");
    while (fread(&se, sizeof(StatusEvents), 1, fp)) {
        printf("%d | %d | %d | %s | %s\n", se.event_id, se.module_id, se.new_status, se.date, se.time);
    }
    fclose(fp);
}