/* ══════════════════════════════════════════
   api.js — Central API client

   API_BASE is determined at runtime:
   1. If window.ENV_API_BASE is set (injected by a build step), use it.
   2. If running on localhost, use http://localhost:8080 (local dev).
   3. Otherwise, use a relative /api path (same-origin, for future).

   For Vercel + Railway:
   - Create frontend/js/env.js with:
       window.ENV_API_BASE = "https://your-app.railway.app";
   - That file is gitignored so you set it manually after deploy,
     OR set VITE_API_BASE if you ever migrate to a bundler.
══════════════════════════════════════════ */

function getApiBase() {
    /* Explicit override — set this after deploying to Railway */
    if (window.ENV_API_BASE) return window.ENV_API_BASE;

    /* Local development fallback */
    if (location.hostname === 'localhost' || location.hostname === '127.0.0.1') {
        return 'http://localhost:8080';
    }

    /* Production fallback — reads from meta tag if present:
       <meta name="api-base" content="https://xxx.railway.app"> */
    const meta = document.querySelector('meta[name="api-base"]');
    if (meta) return meta.getAttribute('content');

    /* Last resort: same origin (won't work unless backend proxied) */
    return '';
}

const API = getApiBase();

async function apiFetch(path, options = {}) {
    const url = API + path;
    const res = await fetch(url, {
        headers: { 'Content-Type': 'application/json', ...options.headers },
        ...options
    });
    const data = await res.json();
    if (!res.ok) throw new Error(data.error || `HTTP ${res.status}`);
    return data;
}

/* Health */
const checkHealth    = ()        => apiFetch('/api/health');
const getStats       = ()        => apiFetch('/api/stats');

/* Students */
const getStudents    = (q='')    => apiFetch('/api/students'   + (q ? '?'+q : ''));
const getStudent     = (id)      => apiFetch(`/api/students/${id}`);
const createStudent  = (body)    => apiFetch('/api/students',  { method:'POST',   body: JSON.stringify(body) });
const updateStudent  = (id,body) => apiFetch(`/api/students/${id}`, { method:'PUT', body: JSON.stringify(body) });
const deleteStudent  = (id)      => apiFetch(`/api/students/${id}`, { method:'DELETE' });

/* Tasks */
const getTasks       = (q='')    => apiFetch('/api/tasks'      + (q ? '?'+q : ''));
const createTask     = (body)    => apiFetch('/api/tasks',     { method:'POST',   body: JSON.stringify(body) });
const updateTask     = (id,body) => apiFetch(`/api/tasks/${id}`,    { method:'PUT', body: JSON.stringify(body) });
const deleteTask     = (id)      => apiFetch(`/api/tasks/${id}`,    { method:'DELETE' });

/* Marks */
const getMarks       = (q='')    => apiFetch('/api/marks'      + (q ? '?'+q : ''));
const createMark     = (body)    => apiFetch('/api/marks',     { method:'POST',   body: JSON.stringify(body) });
const deleteMark     = (id)      => apiFetch(`/api/marks/${id}`,    { method:'DELETE' });

/* Attendance */
const getAttendance    = (q='')  => apiFetch('/api/attendance' + (q ? '?'+q : ''));
const createAttendance = (body)  => apiFetch('/api/attendance',{ method:'POST',   body: JSON.stringify(body) });
const deleteAttendance = (id)    => apiFetch(`/api/attendance/${id}`,{ method:'DELETE' });

/* ── Shared UI helpers ── */
function esc(str) {
    if (!str) return '';
    return String(str)
        .replace(/&/g,'&amp;').replace(/</g,'&lt;')
        .replace(/>/g,'&gt;').replace(/"/g,'&quot;');
}
function fmtDate(d) {
    if (!d) return '—';
    const dt = new Date(d + 'T00:00:00');
    return dt.toLocaleDateString('en-GB', { day:'numeric', month:'short', year:'numeric' });
}
function gradeClass(g)  { return 'grade-' + (g || 'F'); }
function pctColor(pct)  {
    if (pct >= 75) return 'var(--green)';
    if (pct >= 50) return 'var(--yellow)';
    return 'var(--red)';
}

let _toastTimer;
function showToast(msg, isError = false) {
    const el = document.getElementById('toast');
    if (!el) return;
    el.textContent = msg;
    el.className   = 'toast show' + (isError ? ' error' : '');
    clearTimeout(_toastTimer);
    _toastTimer = setTimeout(() => { el.className = 'toast'; }, 3000);
}

async function initStatus() {
    const dot  = document.getElementById('status-dot');
    const text = document.getElementById('status-text');
    if (!dot) return;
    try {
        const d = await checkHealth();
        dot.classList.add('online');
        text.textContent = 'Backend v' + d.version;
    } catch {
        dot.classList.add('offline');
        text.textContent = 'Backend offline';
    }
}
