let allStudents = [];
let editMode    = false;

async function init() {
  await initStatus();
  await loadStudents();
  setupEvents();
}

async function loadStudents(query = '') {
  try {
    allStudents = await getStudents(query);
    renderStudents(allStudents);
    document.getElementById('total-count').textContent = allStudents.length;
  } catch(e) {
    document.getElementById('student-list').innerHTML =
      `<div class="error-state"><div class="empty-icon">⚠</div><p>${esc(e.message)}</p></div>`;
  }
}

function renderStudents(list) {
  const el = document.getElementById('student-list');
  if (!list.length) {
    el.innerHTML = `<div class="empty-state"><div class="empty-icon">👤</div><p>No students found.</p></div>`;
    return;
  }
  el.innerHTML = list.map(s => `
    <div class="item-card" data-id="${s.id}">
      <div class="item-left">
        <div class="avatar">${esc(s.name.charAt(0).toUpperCase())}</div>
        <div class="item-info">
          <div class="item-title">${esc(s.name)}
            ${!s.active ? '<span class="badge badge-red" style="margin-left:.5rem">Inactive</span>' : ''}
          </div>
          <div class="item-meta">
            <span>${esc(s.course)}</span>
            <span>Year ${s.year} · Sem ${esc(s.semester)}</span>
            ${s.email ? `<span>${esc(s.email)}</span>` : ''}
            ${s.phone ? `<span>${esc(s.phone)}</span>` : ''}
          </div>
          <div style="display:flex;flex-wrap:wrap;gap:0.3rem;margin-top:0.4rem">
            ${(s.subjects||[]).map(sub => `<span class="subject-tag">${esc(sub)}</span>`).join('')}
          </div>
        </div>
      </div>
      <div class="item-actions">
        <button class="btn-secondary" style="padding:0.35rem 0.8rem;font-size:0.8rem"
                onclick="openEdit(${s.id})">Edit</button>
        <button class="btn-danger" onclick="handleDelete(${s.id})">Delete</button>
      </div>
    </div>`).join('');
}

function setupEvents() {
  document.getElementById('btn-open-add').addEventListener('click', () => openModal(false));
  document.getElementById('btn-save').addEventListener('click', handleSave);
  document.getElementById('btn-cancel').addEventListener('click', closeModal);
  document.getElementById('btn-modal-close').addEventListener('click', closeModal);
  document.getElementById('modal-overlay').addEventListener('click', e => {
    if (e.target === document.getElementById('modal-overlay')) closeModal();
  });

  /* Live search / filter */
  let debounce;
  function applyFilter() {
    clearTimeout(debounce);
    debounce = setTimeout(() => {
      const q    = document.getElementById('search-input').value.trim();
      const year = document.getElementById('filter-year').value;
      const crs  = document.getElementById('filter-course').value.trim();
      const params = [];
      if (q)    params.push('search=' + encodeURIComponent(q));
      if (year) params.push('year='   + year);
      if (crs)  params.push('course=' + encodeURIComponent(crs));
      loadStudents(params.join('&'));
    }, 300);
  }
  ['search-input','filter-year','filter-course'].forEach(id =>
    document.getElementById(id).addEventListener('input', applyFilter));
  document.getElementById('btn-clear-filter').addEventListener('click', () => {
    ['search-input','filter-year','filter-course'].forEach(id =>
      document.getElementById(id).value = '');
    loadStudents();
  });
}

function openModal(isEdit) {
  editMode = isEdit;
  document.getElementById('modal-title').textContent = isEdit ? 'Edit Student' : 'Add Student';
  document.getElementById('modal-error').textContent = '';
  document.getElementById('modal-overlay').classList.add('open');
  if (!isEdit) clearForm();
}

function clearForm() {
  ['f-name','f-email','f-phone','f-course','f-semester','f-subjects','f-notes','f-enrolled','edit-id']
    .forEach(id => document.getElementById(id).value = '');
  document.getElementById('f-year').value = '1';
}

function closeModal() {
  document.getElementById('modal-overlay').classList.remove('open');
}

function openEdit(id) {
  const s = allStudents.find(x => x.id === id);
  if (!s) return;
  document.getElementById('edit-id').value    = s.id;
  document.getElementById('f-name').value     = s.name;
  document.getElementById('f-email').value    = s.email  || '';
  document.getElementById('f-phone').value    = s.phone  || '';
  document.getElementById('f-course').value   = s.course || '';
  document.getElementById('f-year').value     = s.year   || 1;
  document.getElementById('f-semester').value = s.semester || '';
  document.getElementById('f-subjects').value = (s.subjects||[]).join(', ');
  document.getElementById('f-notes').value    = s.notes  || '';
  document.getElementById('f-enrolled').value = s.enrolled_date || '';
  openModal(true);
}

async function handleSave() {
  const errEl = document.getElementById('modal-error');
  errEl.textContent = '';
  const name     = document.getElementById('f-name').value.trim();
  const email    = document.getElementById('f-email').value.trim();
  const phone    = document.getElementById('f-phone').value.trim();
  const course   = document.getElementById('f-course').value.trim();
  const year     = parseInt(document.getElementById('f-year').value) || 1;
  const semester = document.getElementById('f-semester').value.trim();
  const subStr   = document.getElementById('f-subjects').value.trim();
  const notes    = document.getElementById('f-notes').value.trim();
  const enrolled = document.getElementById('f-enrolled').value;
  const subjects = subStr ? subStr.split(',').map(s => s.trim()).filter(Boolean) : [];

  if (!name) { errEl.textContent = 'Name is required.'; return; }
  if (year < 1 || year > 6) { errEl.textContent = 'Year must be 1–6.'; return; }

  const payload = { name, email, phone, course, year, semester, subjects, notes };
  if (enrolled) payload.enrolled_date = enrolled;

  const btn = document.getElementById('btn-save');
  btn.disabled = true; btn.textContent = 'Saving…';
  try {
    const id = parseInt(document.getElementById('edit-id').value);
    if (editMode && id) {
      await updateStudent(id, payload);
      showToast('Student updated');
    } else {
      await createStudent(payload);
      showToast('Student added');
    }
    closeModal();
    await loadStudents();
  } catch(e) {
    errEl.textContent = e.message;
  } finally {
    btn.disabled = false; btn.textContent = 'Save';
  }
}

async function handleDelete(id) {
  if (!confirm('Delete this student?')) return;
  try {
    await deleteStudent(id);
    showToast('Student deleted');
    await loadStudents();
  } catch(e) {
    showToast(e.message, true);
  }
}

init();
