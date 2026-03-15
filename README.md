# Student Tracker v2.0

A full-stack student management system.
**Backend:** C (raw POSIX sockets, zero libraries) · **Frontend:** HTML/CSS/JS · **Deployed:** Railway + Vercel

---

## Project Structure

```
student_tracker/
├── Dockerfile              ← Railway uses this to build & run the C server
├── railway.toml            ← Railway deployment config
├── vercel.json             ← Vercel deployment config
├── backend/
│   ├── main.c
│   ├── server/             ← TCP socket server (multi-threaded via pthreads)
│   ├── http/               ← Hand-written HTTP/1.1 parser
│   ├── router/             ← URL router
│   ├── middleware/         ← Logging, uptime, request counter
│   ├── routes/             ← One .c/.h pair per API resource
│   ├── storage/
│   │   ├── config.h        ← Reads $PORT, $DATA_DIR, $ALLOWED_ORIGIN env vars
│   │   ├── file_db.c       ← Atomic file writes (write→.tmp→rename)
│   │   ├── students_db.c
│   │   ├── marks_db.c
│   │   ├── tasks_db.c
│   │   └── attendance_db.c
│   ├── models/             ← C struct definitions
│   ├── utils/
│   │   ├── json_helper.c   ← Safe JSON parse + escape
│   │   └── response.c      ← HTTP response helpers
│   └── Makefile
├── frontend/
│   ├── index.html
│   ├── dashboard.html
│   ├── students.html
│   ├── marks.html
│   ├── planner.html
│   ├── attendance.html
│   ├── css/styles.css
│   └── js/
│       ├── env.js          ← ⭐ Set your Railway URL here after deploying
│       ├── api.js          ← Central fetch client (reads env.js)
│       ├── sidebar.js      ← Shared nav injection
│       ├── dashboard.js
│       ├── students.js
│       ├── marks.js
│       ├── planner.js
│       └── attendance.js
└── data/                   ← JSON flat-file database (seed data)
    ├── students.json
    ├── marks.json
    ├── tasks.json
    └── attendance.json
```

---

## Run Locally

```bash
# Build and run the backend
cd backend
make
make run
# Server starts on http://localhost:8080

# Open the frontend in a browser
open frontend/index.html
# Or serve it:
cd frontend && python3 -m http.server 3000
```

---

## Deploy to Railway + Vercel

### Step 1 — Push to GitHub

```bash
cd student_tracker_v2
git init
git add .
git commit -m "Initial commit — Student Tracker v2.0"

# Create repo at github.com → New repository → student-tracker
git remote add origin https://github.com/YOUR_USERNAME/student-tracker.git
git branch -M main
git push -u origin main
```

---

### Step 2 — Deploy Backend on Railway

1. Go to **railway.app** → sign in with GitHub
2. **New Project → Deploy from GitHub repo** → pick `student-tracker`
3. Railway detects the `Dockerfile` automatically and starts building
4. Once live: **Settings → Networking → Generate Domain** — copy your URL
   e.g. `https://student-tracker-production.railway.app`
5. In Railway → **Variables**, add:

| Variable | Value |
|----------|-------|
| `DATA_DIR` | `/app/data` |
| `ALLOWED_ORIGIN` | `https://your-app.vercel.app` *(set this after Vercel step)* |

6. Verify: open `https://your-railway-url.railway.app/api/health` in a browser
   You should see: `{"status":"ok","service":"Student Tracker","version":"2.0",...}`

> **Persistent storage:** Railway containers restart occasionally and lose ephemeral data.
> For persistent data go to your Railway service → **Volumes → New Volume → Mount path: `/app/data`**

---

### Step 3 — Point the Frontend at Railway

Edit **`frontend/js/env.js`** — replace the placeholder URL:

```js
window.ENV_API_BASE = "https://student-tracker-production.railway.app";
```

Commit and push:

```bash
git add frontend/js/env.js
git commit -m "Set Railway backend URL"
git push
```

---

### Step 4 — Deploy Frontend on Vercel

1. Go to **vercel.com** → sign in with GitHub
2. **New Project → Import** → select `student-tracker`
3. Leave **Root Directory** as `.` (Vercel reads `vercel.json` automatically)
4. Click **Deploy** → copy your Vercel URL e.g. `https://student-tracker-xyz.vercel.app`
5. Back in Railway → **Variables** → update `ALLOWED_ORIGIN` to your Vercel URL
6. Click **Redeploy** in Railway

---

### Step 5 — Verify

Open your Vercel URL → go to **Dashboard** → the status dot in the sidebar should turn **green** (Backend online ✓)

---

## API Reference

### System
| Method | Endpoint | Description |
|--------|----------|-------------|
| GET | `/api/health` | Health check + uptime + version |
| GET | `/api/stats` | Full dashboard statistics |

### Students — supports `?search=&year=&course=`
| Method | Endpoint | Description |
|--------|----------|-------------|
| GET | `/api/students` | List all students |
| GET | `/api/students/{id}` | Get one student |
| POST | `/api/students` | Create student |
| PUT | `/api/students/{id}` | Update student |
| DELETE | `/api/students/{id}` | Delete student |

### Marks — supports `?student_id=&subject=`
| Method | Endpoint | Description |
|--------|----------|-------------|
| GET | `/api/marks` | All marks |
| GET | `/api/marks/{student_id}` | Marks for one student |
| POST | `/api/marks` | Add mark |
| DELETE | `/api/marks/{id}` | Delete mark |

### Tasks — supports `?completed=&priority=&student_id=`
| Method | Endpoint | Description |
|--------|----------|-------------|
| GET | `/api/tasks` | All tasks |
| POST | `/api/tasks` | Create task |
| PUT | `/api/tasks/{id}` | Update task (any field) |
| DELETE | `/api/tasks/{id}` | Delete task |

### Attendance — supports `?student_id=&subject=&from=&to=`
| Method | Endpoint | Description |
|--------|----------|-------------|
| GET | `/api/attendance` | All records |
| POST | `/api/attendance` | Mark attendance |
| DELETE | `/api/attendance/{id}` | Delete record |

---

## Environment Variables

| Variable | Default | Description |
|----------|---------|-------------|
| `PORT` | `8080` | Port the server binds to (Railway sets this automatically) |
| `DATA_DIR` | `../data` | Directory for JSON data files |
| `ALLOWED_ORIGIN` | `*` | CORS allowed origin (set to your Vercel URL in production) |

---

## Architecture

- **No external libraries** — entire HTTP stack hand-written in C using POSIX sockets
- **Multi-threaded** — one `pthread` per connection, detached (no join needed)
- **Atomic writes** — data saved via write-to-`.tmp` then `rename()`, prevents corruption on crash
- **Two-stage Docker build** — compiles in `gcc:13`, runs in `debian:bookworm-slim` (smaller image)
- **Runtime config** — `PORT`, `DATA_DIR`, `ALLOWED_ORIGIN` all read from environment variables at startup
