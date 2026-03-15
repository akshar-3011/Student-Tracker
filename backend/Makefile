CC      = gcc
CFLAGS  = -Wall -Wextra -g -pthread -I.
TARGET  = build/student_tracker

SOURCES = main.c                          \
          server/server.c                 \
          http/http_parser.c              \
          router/router.c                 \
          middleware/middleware.c          \
          routes/health_route.c           \
          routes/students_route.c         \
          routes/planner_route.c          \
          routes/marks_route.c            \
          routes/stats_route.c            \
          routes/attendance_route.c       \
          routes/system_stats_route.c     \
          routes/system_routes_route.c    \
          storage/file_db.c               \
          storage/students_db.c           \
          storage/tasks_db.c              \
          storage/marks_db.c              \
          storage/attendance_db.c         \
          utils/response.c                \
          utils/json_helper.c

all: build $(TARGET)

build:
	mkdir -p build

$(TARGET): $(SOURCES)
	$(CC) $(CFLAGS) $(SOURCES) -o $(TARGET)
	@echo ""
	@echo "  ✓ Build successful: $(TARGET)"
	@echo "  Run with: make run"
	@echo ""

run: all
	cd build && ../$(TARGET)

clean:
	rm -rf build/

.PHONY: all run clean build
