let allMarks    = [];
let allStudents = [];
let filterSid   = '';
let filterExam  = '';

async function init() {
  await initStatus();
  await Promise.all([loadStudents(), loadMarks()]);
  setupEvents();
}

async function loadStudents() {
  try {
    allStudents = await getStudents();
    const sel   = document.getElementById('input-student');
    const fsel  = document.getElementById('filter-student');
    allStudents.forEach(s => {
      const opt = `<option value="${s.id}">${esc(s.name)}</option>`;
      sel.insertAdjacentHTML('beforeend', opt);
      fsel.insertAdjacentHTML('beforeend', `<option value="${s.id}">${esc(s.name)}</option>`);
    });
  } catch {}
}

async function loadMarks() {
  try {
    allMarks = await getMarks();
    renderMarks();
    updateStrip(allMarks);
    document.getElementById('total-entries').textContent = allMarks.length;
  } catch(e) {
    document.getElementById('marks-list').innerHTML =
      `<div class="error-state"><p>${esc(e.message)}</p></div>`;
  }
}

function getFiltered() {
  return allMarks.filter(m => {
    if (filterSid  && m.student_id != filterSid)     return false;
    if (filterExam && m.exam_type  !== filterExam)   return false;
    return true;
  });
}

function renderMarks() {
  const list     = getFiltered();
  const marksList = document.getElementById('marks-list');

  updateStrip(list);
  document.getElementById('total-entries').textContent = list.length;

  if (!list.length) {
    marksList.innerHTML = `<div class="empty-state"><div class="empty-icon">📊</div><p>No marks recorded.</p></div>`;
    return;
  }

  marksList.innerHTML = list.map(m => {
    const pct     = Math.round((m.marks / m.max_marks) * 100);
    const grade   = m.grade || (pct>=90?'A':pct>=75?'B':pct>=60?'C':pct>=40?'D':'F');
    const sname   = (allStudents.find(s => s.id === m.student_id)||{}).name || `ID ${m.student_id}`;
    const barCol  = pctColor(pct);
    return `
      <div class="item-card">
        <div class="item-left" style="flex:1">
          <div class="item-info" style="width:100%">
            <div style="display:flex;align-items:center;gap:0.5rem;justify-content:space-between">
              <span class="item-title">${esc(m.subject)}</span>
              <span class="badge ${gradeClass(grade)}">${grade}</span>
            </div>
            <div class="item-meta">
              <span>${esc(sname)}</span>
              <span class="badge badge-blue" style="font-size:0.7rem">${esc(m.exam_type||'General')}</span>
              <span>${m.marks} / ${m.max_marks} (${pct}%)</span>
              ${m.date ? `<span>${fmtDate(m.date)}</span>` : ''}
            </div>
            <div class="marks-bar-wrap">
              <div class="marks-bar" style="width:${pct}%;background:${barCol}"></div>
            </div>
          </div>
        </div>
        <div class="item-actions">
          <button class="btn-danger" onclick="handleDelete(${m.id})">Delete</button>
        </div>
      </div>`;
  }).join('');
}

function updateStrip(list) {
  const strip = document.getElementById('stats-strip');
  if (!list.length) { strip.style.display = 'none'; return; }
  strip.style.display = 'flex';
  const pcts = list.map(m => Math.round(m.marks * 100 / m.max_marks));
  const avg  = Math.round(pcts.reduce((a,b)=>a+b,0) / pcts.length);
  document.getElementById('strip-avg').textContent   = avg + '%';
  document.getElementById('strip-high').textContent  = Math.max(...pcts) + '%';
  document.getElementById('strip-low').textContent   = Math.min(...pcts) + '%';
  document.getElementById('strip-count').textContent = list.length;
}

function setupEvents() {
  document.getElementById('btn-add').addEventListener('click', handleAdd);
  document.getElementById('filter-student').addEventListener('change', e => {
    filterSid = e.target.value; renderMarks();
  });
  document.getElementById('filter-exam').addEventListener('change', e => {
    filterExam = e.target.value; renderMarks();
  });
}

async function handleAdd() {
  const errEl      = document.getElementById('form-error');
  errEl.textContent = '';
  const student_id = parseInt(document.getElementById('input-student').value);
  const subject    = document.getElementById('input-subject').value.trim();
  const exam_type  = document.getElementById('input-exam-type').value;
  const marks      = parseInt(document.getElementById('input-marks').value);
  const max_marks  = parseInt(document.getElementById('input-max-marks').value) || 100;
  const date       = document.getElementById('input-date').value;

  if (!student_id)       { errEl.textContent = 'Select a student.';          return; }
  if (!subject)          { errEl.textContent = 'Subject is required.';       return; }
  if (isNaN(marks)||marks<0) { errEl.textContent = 'Enter valid marks.';     return; }
  if (marks > max_marks) { errEl.textContent = 'Marks exceed maximum.';      return; }

  const btn = document.getElementById('btn-add');
  btn.disabled = true; btn.textContent = 'Adding…';
  try {
    await createMark({ student_id, subject, exam_type, marks, max_marks, date });
    document.getElementById('input-subject').value  = '';
    document.getElementById('input-marks').value    = '';
    document.getElementById('input-date').value     = '';
    await loadMarks();
    showToast('Mark added');
  } catch(e) {
    errEl.textContent = e.message;
  } finally {
    btn.disabled = false; btn.textContent = '+ Add Mark';
  }
}

async function handleDelete(id) {
  try {
    allMarks = allMarks.filter(m => m.id !== id);
    renderMarks();
    await deleteMark(id);
    showToast('Mark deleted');
  } catch(e) {
    await loadMarks();
    showToast(e.message, true);
  }
}

init();
