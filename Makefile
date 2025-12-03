CC = gcc
CFLAGS = -Wall -Werror -Wextra
TARGET = build_db

# Barcha object fayllar
OBJS = modules_db.o shared.o modules.o levels.o status_events.o

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) $(OBJS) -o ../build/$(TARGET)

# Har bir fayl uchun qoida
modules_db.o: modules_db.c database.h
	$(CC) $(CFLAGS) -c modules_db.c

shared.o: shared.c database.h
	$(CC) $(CFLAGS) -c shared.c

modules.o: modules.c database.h
	$(CC) $(CFLAGS) -c modules.c

levels.o: levels.c database.h
	$(CC) $(CFLAGS) -c levels.c

status_events.o: status_events.c database.h
	$(CC) $(CFLAGS) -c status_events.c

clean:
	rm -f *.o ../build/$(TARGET) *.idx ../materials/*.idx