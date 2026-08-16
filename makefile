CC = gcc
CFLAGS = -Wall -Wextra -Wpedantic -std=c11 -Iinclude

TARGET = cdb

SOURCES = src/main.c src/database.c src/table.c src/record.c src/query.c src/utils.c src/file_manager.c src/index.c src/logger.c src/backup.c

TEST_SOURCES = src/database.c src/table.c src/record.c src/query.c src/utils.c src/file_manager.c src/index.c src/logger.c src/backup.c

TEST_FILES = tests/test_main.c tests/test_helpers.c tests/test_database.c tests/test_table.c tests/test_record.c tests/test_query.c tests/test_file_manager.c tests/test_index.c tests/test_utils.c

all:
	$(CC) $(CFLAGS) $(SOURCES) -o $(TARGET)

run: all
	./$(TARGET)

debug: CFLAGS += -DDEBUG -g
debug: clean all

release: clean all

test:
	$(CC) $(CFLAGS) $(TEST_FILES) $(TEST_SOURCES) -o cdb_tests
	./cdb_tests

clean:
	rm -f $(TARGET) cdb_tests

.PHONY: all run debug release test clean