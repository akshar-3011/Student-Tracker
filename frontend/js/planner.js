let allTasks     = [];
let activeFilter = 'all';
let filterPrio   = '';

async function init() {
  await initStatus();
  await loadStudentOptions();
  await loadTasks();
  setupEvents();
}

async function loadStudentOptions() {
  try {
    const students = await getStudents();
    const sel = document.getElementById('input-student');
    students.forEach(s => {
      sel.insertAdjacentHTML('beforeend',
        `<option value="${s.id}">${esc(s.name)}</option>`);
    });
  } catch {}
}

async function loadTasks() {
  try {
    allTasks = await getTasks();
    render();
    updateStats();
  } catch(e) {
    document.getElementById('task-list').innerHTML =
      `<div class="error-state"><div class="empty-icon">⚠</div><p>${esc(e.message)}</p><p style="font-size:0.78rem;color:var(--text-dim)">Is the backend running?</p></div>`;
  }
}

function getFiltered() {
  return allTasks.filter(t => {
    if (activeFilter === 'pending'   &&  t.completed) return false;
    if (activeFilter === 'completed' && !t.completed) return false;
    if (filterPrio && t.priority !== filterPrio) return false;
    return true;
  });
}

const PRIO_COLOR = { high:'var(--red)', medium:'var(--yellow)', low:'var(--green)' };
const PRIO_ICON  = { high:'🔴', medium:'🟡', low:'🟢' };

function render() {
  const list = getFiltered();
  const el   = document.getElementById('task-list');
  if (!list.length) {
    el.innerHTML = `<div class="empty-state"><div class="empty-icon">📋</div><p>No tasks here.</p></div>`;
    return;
  }
  el.innerHTML = list.map(t => `
    <div class="item-card ${t.completed ? 'completed' : ''}" data-id="${t.id}">
      <div class="item-left">
        <div class="check-circle ${t.completed ? 'checked' : ''}"
             onclick="handleComplete(${t.id})" title="Toggle complete">
          ${t.completed ? '✓' : ''}
        </div>
        <div class="item-info">
          <div class="item-title">${esc(t.title)}</div>
          <div class="item-meta">
            ${t.subject ? `<span>${esc(t.subject)}</span>` : ''}
            ${t.deadline ? `<span>Due ${fmtDate(t.deadline)}</span>` : ''}
            <span style="color:${PRIO_COLOR[t.priority]||'var(--text-muted)'}">${PRIO_ICON[t.priority]||''} ${t.priority||'medium'}</span>
            ${t.completed ? '<span class="badge badge-green">Done</span>' : ''}
          </div>
        </div>
      </div>
      <div class="item-actions">
        ${!t.completed ? `<button class="btn-success" onclick="handleComplete(${t.id})">✓ Complete</button>` : ''}
        <button class="btn-danger" onclick="handleDelete(${t.id})">Delete</button>
      </div>
    </div>`).join('');
}

function updateStats() {
  const done    = allTasks.filter(t =>  t.completed).length;
  const pending = allTasks.filter(t => !t.completed).length;
  document.getElementById('total-count').textContent   = allTasks.length;
  document.getElementById('done-count').textContent    = done;
  document.getElementById('pending-count').textContent = pending;
}

function setupEvents() {
  document.getElementById('btn-add').addEventListener('click', handleAdd);
  document.getElementById('input-title').addEventListener('keydown', e => {
    if (e.key === 'Enter') handleAdd();
  });
  document.querySelectorAll('.filter-tab').forEach(btn => {
    btn.addEventListener('click', () => {
      document.querySelectorAll('.filter-tab').forEach(b => b.classList.remove('active'));
      btn.classList.add('active');
      activeFilter = btn.dataset.filter;
      render();
    });
  });
  document.getElementById('filter-priority').addEventListener('change', e => {
    filterPrio = e.target.value; render();
  });
}

async function handleAdd() {
  const errEl  = document.getElementById('form-error');
  errEl.textContent = '';
  const title      = document.getElementById('input-title').value.trim();
  const subject    = document.getElementById('input-subject').value.trim();
  const deadline   = document.getElementById('input-deadline').value;
  const priority   = document.getElementById('input-priority').value;
  const student_id = parseInt(document.getElementById('input-student').value) || 0;

  if (!title) { errEl.textContent = 'Title is required.'; return; }

  const btn = document.getElementById('btn-add');
  btn.disabled = true; btn.textContent = 'Adding…';
  try {
    await createTask({ title, subject, deadline, priority, student_id });
    document.getElementById('input-title').value   = '';
    document.getElementById('input-subject').value = '';
    document.getElementById('input-deadline').value = '';
    await loadTasks();
    showToast('Task added');
  } catch(e) {
    errEl.textContent = e.message;
  } finally {
    btn.disabled = false; btn.textContent = '+ Add Task';
  }
}

async function handleComplete(id) {
  const task = allTasks.find(t => t.id === id);
  if (!task) return;
  const newVal = !task.completed;
  task.completed = newVal; /* optimistic */
  render(); updateStats();
  try {
    await updateTask(id, { completed: newVal });
    showToast(newVal ? 'Task completed ✓' : 'Task reopened');
  } catch(e) {
    task.completed = !newVal; render(); updateStats();
    showToast(e.message, true);
  }
}

async function handleDelete(id) {
  const removed = allTasks.find(t => t.id === id);
  allTasks = allTasks.filter(t => t.id !== id);
  render(); updateStats();
  try {
    await deleteTask(id);
    showToast('Task deleted');
  } catch(e) {
    if (removed) allTasks.push(removed);
    render(); updateStats();
    showToast(e.message, true);
  }
}

init();
