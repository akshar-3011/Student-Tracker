# ─────────────────────────────────────────────
# Stage 1: Build the C server
# ─────────────────────────────────────────────
FROM gcc:13 AS builder

WORKDIR /build

# Copy everything needed to compile
COPY backend/ ./backend/

# Compile — identical flags to the Makefile
RUN gcc -Wall -Wextra -O2 -pthread -I./backend \
    backend/main.c \
    backend/server/server.c \
    backend/http/http_parser.c \
    backend/router/router.c \
    backend/middleware/middleware.c \
    backend/routes/health_route.c \
    backend/routes/students_route.c \
    backend/routes/planner_route.c \
    backend/routes/marks_route.c \
    backend/routes/stats_route.c \
    backend/routes/attendance_route.c \
    backend/routes/system_stats_route.c \
    backend/routes/system_routes_route.c \
    backend/storage/file_db.c \
    backend/storage/students_db.c \
    backend/storage/tasks_db.c \
    backend/storage/marks_db.c \
    backend/storage/attendance_db.c \
    backend/utils/response.c \
    backend/utils/json_helper.c \
    -o student_tracker

# ─────────────────────────────────────────────
# Stage 2: Minimal runtime image
# ─────────────────────────────────────────────
FROM debian:bookworm-slim

WORKDIR /app

# Copy compiled binary from builder stage
COPY --from=builder /build/student_tracker ./student_tracker

# Copy seed data files
COPY data/ ./data/

# DATA_DIR tells the server where to find/write JSON files
ENV DATA_DIR=/app/data

# Railway injects PORT automatically — we just document it here
EXPOSE 8080

# Run the server
CMD ["./student_tracker"]
