let allAtt      = [];
let allStudents = [];

async function init() {
  await initStatus();
  await loadStudents();
  await loadAttendance();
  setupEvents();
  /* Default today's date */
  document.getElementById('input-date').value = new Date().toISOString().slice(0,10);
}

async function loadStudents() {
  try {
    allStudents = await getStudents();
    const sel  = document.getElementById('input-student');
    const fsel = document.getElementById('filter-student');
    allStudents.forEach(s => {
      const opt = `<option value="${s.id}">${esc(s.name)}</option>`;
      sel.insertAdjacentHTML('beforeend', opt);
      fsel.insertAdjacentHTML('beforeend', opt);
    });
  } catch {}
}

async function loadAttendance(query = '') {
  try {
    allAtt = await getAttendance(query);
    render(allAtt);
    updateStrip(allAtt);
    document.getElementById('total-att').textContent = allAtt.length;
  } catch(e) {
    document.getElementById('att-list').innerHTML =
      `<div class="error-state"><p>${esc(e.message)}</p></div>`;
  }
}

function render(list) {
  const el = document.getElementById('att-list');
  if (!list.length) {
    el.innerHTML = `<div class="empty-state"><div class="empty-icon">✅</div><p>No attendance records.</p></div>`;
    return;
  }
  const sorted = [...list].sort((a,b) => b.date.localeCompare(a.date));
  el.innerHTML = sorted.map(a => {
    const sname  = (allStudents.find(s => s.id === a.student_id)||{}).name || `ID ${a.student_id}`;
    const cls    = { present:'att-present', absent:'att-absent', late:'att-late' }[a.status] || '';
    const icon   = { present:'✓', absent:'✗', late:'~' }[a.status] || '?';
    const bdgCls = { present:'badge-green', absent:'badge-red', late:'badge-yellow' }[a.status] || '';
    return `
      <div class="item-card">
        <div class="item-left">
          <div class="avatar ${cls}" style="font-size:1.2rem">${icon}</div>
          <div class="item-info">
            <div class="item-title">${esc(sname)}</div>
            <div class="item-meta">
              <span>${esc(a.subject)}</span>
              <span>${fmtDate(a.date)}</span>
              <span class="badge ${bdgCls}">${a.status}</span>
            </div>
          </div>
        </div>
        <div class="item-actions">
          <button class="btn-danger" onclick="handleDelete(${a.id})">Delete</button>
        </div>
      </div>`;
  }).join('');
}

function updateStrip(list) {
  const strip = document.getElementById('stats-strip');
  if (!list.length) { strip.style.display = 'none'; return; }
  strip.style.display = 'flex';
  const p = list.filter(a => a.status === 'present').length;
  const ab= list.filter(a => a.status === 'absent').length;
  const l = list.filter(a => a.status === 'late').length;
  const rate = list.length > 0 ? Math.round((p + l) * 100 / list.length) : 0;
  document.getElementById('strip-present').textContent = p;
  document.getElementById('strip-absent').textContent  = ab;
  document.getElementById('strip-late').textContent    = l;
  document.getElementById('strip-rate').textContent    = rate + '%';
}

function setupEvents() {
  document.getElementById('btn-add').addEventListener('click', handleAdd);
  document.getElementById('btn-clear').addEventListener('click', () => {
    ['filter-student','filter-subject','filter-from','filter-to']
      .forEach(id => document.getElementById(id).value = '');
    loadAttendance();
  });
  let debounce;
  function applyFilter() {
    clearTimeout(debounce);
    debounce = setTimeout(() => {
      const sid  = document.getElementById('filter-student').value;
      const subj = document.getElementById('filter-subject').value.trim();
      const from = document.getElementById('filter-from').value;
      const to   = document.getElementById('filter-to').value;
      const p = [];
      if (sid)  p.push('student_id=' + sid);
      if (subj) p.push('subject='    + encodeURIComponent(subj));
      if (from) p.push('from='       + from);
      if (to)   p.push('to='         + to);
      loadAttendance(p.join('&'));
    }, 300);
  }
  ['filter-student','filter-subject','filter-from','filter-to']
    .forEach(id => document.getElementById(id).addEventListener('change', applyFilter));
  document.getElementById('filter-subject').addEventListener('input', applyFilter);
}

async function handleAdd() {
  const errEl     = document.getElementById('form-error');
  errEl.textContent = '';
  const student_id = parseInt(document.getElementById('input-student').value);
  const subject    = document.getElementById('input-subject').value.trim();
  const date       = document.getElementById('input-date').value;
  const status     = document.getElementById('input-status').value;

  if (!student_id) { errEl.textContent = 'Select a student.';  return; }
  if (!subject)    { errEl.textContent = 'Subject is required.'; return; }

  const btn = document.getElementById('btn-add');
  btn.disabled = true; btn.textContent = 'Marking…';
  try {
    await createAttendance({ student_id, subject, date, status });
    document.getElementById('input-subject').value = '';
    await loadAttendance();
    showToast('Attendance marked');
  } catch(e) {
    errEl.textContent = e.message;
  } finally {
    btn.disabled = false; btn.textContent = '+ Mark Attendance';
  }
}

async function handleDelete(id) {
  try {
    allAtt = allAtt.filter(a => a.id !== id);
    render(allAtt); updateStrip(allAtt);
    await deleteAttendance(id);
    showToast('Record deleted');
  } catch(e) {
    await loadAttendance();
    showToast(e.message, true);
  }
}

init();
