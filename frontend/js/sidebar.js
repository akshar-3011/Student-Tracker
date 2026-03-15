/* Inject sidebar HTML and mark active link */
(function() {
  const pages = [
    { href:'index.html',      icon:'🏠', label:'Home' },
    { href:'dashboard.html',  icon:'📈', label:'Dashboard' },
    { href:'students.html',   icon:'👤', label:'Students' },
    { href:'marks.html',      icon:'📊', label:'Marks' },
    { href:'planner.html',    icon:'📋', label:'Planner' },
    { href:'attendance.html', icon:'✅', label:'Attendance' },
  ];
  const current = location.pathname.split('/').pop() || 'index.html';
  const nav = document.querySelector('.sidebar nav');
  if (!nav) return;
  nav.innerHTML = pages.map(p =>
    `<a href="${p.href}" class="nav-item${p.href === current ? ' active' : ''}">
       <span class="nav-icon">${p.icon}</span><span>${p.label}</span>
     </a>`
  ).join('');
})();
