async function init() {
  await initStatus();
  await loadDashboard();
  document.getElementById('btn-refresh').addEventListener('click', loadDashboard);
}

async function loadDashboard() {
  try {
    const s = await getStats();
    renderStats(s);
    renderGradeDist(s);
    renderSubjectBreakdown(s.subject_breakdown || []);
  } catch(e) {
    showToast('Could not load dashboard: ' + e.message, true);
  }
}

function renderStats(s) {
  setText('d-students',       s.total_students);
  setText('d-active-students', s.active_students + ' active');
  setText('d-completed',      s.completed_tasks);
  setText('d-task-rate',      s.completion_rate + '% completion');
  setText('d-pending',        s.pending_tasks);
  setText('d-avg',            s.overall_avg_pct > 0 ? s.overall_avg_pct + '%' : '—');
  setText('d-marks-entries',  s.total_marks_entries + ' entries');
  setText('d-att-rate',       s.attendance_rate > 0 ? s.attendance_rate + '%' : '—');
  setText('d-att-total',      s.attendance_total + ' records');

  const pct = s.completion_rate || 0;
  document.getElementById('progress-fill').style.width = pct + '%';
  setText('progress-pct',    pct + '%');
  setText('progress-detail', `${s.completed_tasks} of ${s.total_tasks} tasks completed`);

  const weak = s.weak_subject || 'N/A';
  const wavg = s.weak_subject_avg || 0;
  setText('alert-subject', weak);
  setText('alert-score',   wavg > 0 ? 'Average: ' + wavg + '%' : '');
  setText('alert-msg', wavg > 0 && wavg < 60 ? '⚠ Needs attention' :
                         wavg > 0 ? 'Lowest average subject' : 'No marks data yet');

  setText('best-subject', s.best_subject || '—');
  setText('best-score',   s.best_subject_avg > 0 ? 'Average: ' + s.best_subject_avg + '%' : '');

  setText('att-present', '✓ ' + (s.attendance_present || 0) + ' present');
  setText('att-absent',  '✗ ' + (s.attendance_absent  || 0) + ' absent');
  setText('att-late',    '~ ' + (s.attendance_late    || 0) + ' late');
}

function renderGradeDist(s) {
  const gd   = s.grade_distribution || {};
  const total = Object.values(gd).reduce((a,b) => a+b, 0);
  const el = document.getElementById('grade-dist');
  if (!total) { el.innerHTML = '<div class="empty-state" style="padding:1rem">No marks data</div>'; return; }

  el.innerHTML = ['A','B','C','D','F'].map(g => `
    <div class="grade-pill ${gradeClass(g)}">
      <span class="gp-letter">${g}</span>
      <span class="gp-count">${gd[g] || 0}</span>
    </div>`).join('');
}

function renderSubjectBreakdown(subjects) {
  const el = document.getElementById('subj-breakdown');
  if (!subjects.length) {
    el.innerHTML = '<div class="empty-state" style="padding:1.5rem">No marks recorded yet.</div>';
    return;
  }
  const sorted = [...subjects].sort((a,b) => b.avg - a.avg);
  el.innerHTML = sorted.map(s => `
    <div class="subj-row">
      <div style="white-space:nowrap;overflow:hidden;text-overflow:ellipsis">${esc(s.subject)}</div>
      <div class="subj-bar-bg">
        <div class="subj-bar" style="width:${s.avg}%;background:${pctColor(s.avg)}"></div>
      </div>
      <div style="font-family:var(--font-mono);text-align:right">${s.avg}%</div>
      <div style="color:var(--text-dim)">${s.count} entry${s.count>1?'s':''}</div>
    </div>`).join('');
}

function setText(id, val) {
  const el = document.getElementById(id);
  if (el) el.textContent = val;
}

init();
