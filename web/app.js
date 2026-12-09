// AI assistance: written with the help of Claude (Anthropic). Author: Rustamjon Qosimjonov.
'use strict';
/* SmallWins front end. It only displays things and sends clicks to the C++ program;
   all rules (XP, levels, streaks, coins) are calculated by the C++ backend. */

/* ======================= helpers ======================= */
const $ = (selector, root = document) => root.querySelector(selector);
const $$ = (selector, root = document) => Array.from(root.querySelectorAll(selector));
const reducedMotion = () => !!(window.matchMedia && window.matchMedia('(prefers-reduced-motion: reduce)').matches);

function esc(text) {
  return String(text).replace(/[&<>"']/g, (c) => ({ '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;', "'": '&#39;' }[c]));
}

const DAY_SHORT = ['Mon', 'Tue', 'Wed', 'Thu', 'Fri', 'Sat', 'Sun'];
const DAY_LETTER = ['M', 'T', 'W', 'T', 'F', 'S', 'S'];
const DEFAULT_ICON = '🌱';
const EMOJIS = ['📚', '🏃', '💧', '🧘', '🥗', '😴', '✍️', '💻', '🎸', '🧹', '🦷', '🚶', '🏋️', '🍎', '🌱', '📖',
  '🎨', '☀️', '🧠', '💊', '🐶', '📝', '🗣️', '🎧', '🚴', '🏊', '🛏️', '☕', '⭐', '❤️', '🎯', '🌙',
  '🍳', '📞', '🧺', '💰', '🙏', '🌿', '🎹', '🧩'];
const DIFFICULTIES = [
  { value: 1, label: 'Easy', xp: 10 },
  { value: 2, label: 'Medium', xp: 20 },
  { value: 3, label: 'Hard', xp: 30 },
];
const PRESETS = {
  weekdays: [1, 1, 1, 1, 1, 0, 0],
  weekend: [0, 0, 0, 0, 0, 1, 1],
  everyday: [1, 1, 1, 1, 1, 1, 1],
};
const LEVEL_MESSAGES = {
  2: 'The first step is behind you. A habit begins as a single decision, and you have chosen it again and again.',
  3: 'You are learning the craft of showing up. The routine is beginning to hold its shape.',
  4: 'Your steady effort is no longer a hope but a record. Be proud of what you have built.',
  5: 'Commitment is quiet work. You have chosen it day after day, and it shows.',
  6: 'Discipline is a form of self-respect, and you wear it well.',
  7: 'Through ordinary days and hard ones, you kept going. That is what experience is made of.',
  8: 'Few reach this height. What you do each day now shapes who you are.',
  9: 'Your consistency has become your character. Stand tall, for you have earned this.',
  10: 'You have reached the summit. Your name belongs among those who simply never stopped.',
};

let state = null;
let activeTab = 'habits';
let firstHabitRender = true;

/* ======================= sound (made with the browser, no files) ======================= */
const Sound = (() => {
  let ctx = null;
  let muted = false;
  try { muted = localStorage.getItem('sw_muted') === '1'; } catch (e) { muted = false; }

  function context() {
    if (!ctx) {
      const AudioCtx = window.AudioContext || window.webkitAudioContext;
      if (!AudioCtx) return null;
      ctx = new AudioCtx();
    }
    if (ctx.state === 'suspended') ctx.resume();
    return ctx;
  }

  function tone(freq, start, duration, type = 'sine', volume = 0.12) {
    if (muted) return;
    const c = context();
    if (!c) return;
    const t = c.currentTime + start;
    const osc = c.createOscillator();
    const gain = c.createGain();
    osc.type = type;
    osc.frequency.setValueAtTime(freq, t);
    gain.gain.setValueAtTime(0.0001, t);
    gain.gain.exponentialRampToValueAtTime(volume, t + 0.02);
    gain.gain.exponentialRampToValueAtTime(0.0001, t + duration);
    osc.connect(gain);
    gain.connect(c.destination);
    osc.start(t);
    osc.stop(t + duration + 0.05);
  }

  const sounds = {
    pop: () => tone(740, 0, 0.1, 'sine', 0.08),
    complete: () => { tone(660, 0, 0.14); tone(880, 0.1, 0.24); },
    coin: () => { tone(1250, 0, 0.09, 'triangle', 0.09); tone(1650, 0.08, 0.2, 'triangle', 0.09); },
    streak: () => { tone(523, 0, 0.14); tone(659, 0.1, 0.14); tone(784, 0.2, 0.26); },
    golden: () => { tone(523, 0, 0.14); tone(659, 0.1, 0.14); tone(784, 0.2, 0.14); tone(1047, 0.3, 0.4); },
    reward: () => { tone(784, 0, 0.12); tone(988, 0.1, 0.12); tone(1175, 0.2, 0.3); },
    lost: () => { tone(330, 0, 0.25, 'triangle', 0.1); tone(247, 0.2, 0.4, 'triangle', 0.1); },
    error: () => tone(190, 0, 0.22, 'triangle', 0.1),
    levelup: () => {
      tone(392, 0, 0.3, 'triangle', 0.1); tone(523, 0.28, 0.3, 'triangle', 0.1);
      tone(659, 0.56, 0.3, 'triangle', 0.1); tone(784, 0.84, 0.3, 'triangle', 0.1);
      tone(1047, 1.14, 1.1, 'triangle', 0.13); tone(784, 1.14, 1.1, 'sine', 0.07); tone(523, 1.14, 1.1, 'sine', 0.07);
    },
  };

  return {
    play(name) { if (sounds[name]) sounds[name](); },
    isMuted() { return muted; },
    toggle() {
      muted = !muted;
      try { localStorage.setItem('sw_muted', muted ? '1' : '0'); } catch (e) { /* ignore */ }
      if (!muted) sounds.pop();
      return muted;
    },
  };
})();

/* ======================= confetti ======================= */
const fxCanvas = $('#fx');
const fx = fxCanvas && fxCanvas.getContext ? fxCanvas.getContext('2d') : null;
let particles = [];
let fxRunning = false;
const CONFETTI_COLORS = ['#ff8a3d', '#ffb98a', '#f6b93b', '#ff6f59', '#e8556d', '#ffd9a8'];

function resizeFx() {
  if (!fx) return;
  const ratio = window.devicePixelRatio || 1;
  fxCanvas.width = Math.floor(window.innerWidth * ratio);
  fxCanvas.height = Math.floor(window.innerHeight * ratio);
  fx.setTransform(ratio, 0, 0, ratio, 0, 0);
}
window.addEventListener('resize', resizeFx);
resizeFx();

function addParticle(x, y, vx, vy, size, life, gravity) {
  particles.push({
    x, y, vx, vy, size, life, max: life, gravity,
    rotation: Math.random() * 6.28, spin: (Math.random() - 0.5) * 0.3,
    color: CONFETTI_COLORS[Math.floor(Math.random() * CONFETTI_COLORS.length)],
    round: Math.random() < 0.4,
  });
}

function burst(x, y, count = 30) {
  if (!fx || reducedMotion()) return;
  for (let i = 0; i < count; i++) {
    const angle = Math.random() * Math.PI * 2;
    const speed = 3 + Math.random() * 6;
    addParticle(x, y, Math.cos(angle) * speed, Math.sin(angle) * speed - 3, 5 + Math.random() * 5, 60 + Math.random() * 30, 0.26);
  }
  startFx();
}

function rain(count = 130) {
  if (!fx || reducedMotion()) return;
  for (let i = 0; i < count; i++) {
    addParticle(Math.random() * window.innerWidth, -20 - Math.random() * window.innerHeight * 0.6,
      (Math.random() - 0.5) * 1.6, 1.5 + Math.random() * 2.6, 5 + Math.random() * 6, 280 + Math.random() * 140, 0.02);
  }
  startFx();
}

function startFx() {
  if (fxRunning || !fx) return;
  fxRunning = true;
  requestAnimationFrame(stepFx);
}

function stepFx() {
  fx.clearRect(0, 0, window.innerWidth, window.innerHeight);
  particles = particles.filter((p) => p.life > 0 && p.y < window.innerHeight + 40);
  for (const p of particles) {
    p.vy += p.gravity;
    p.x += p.vx;
    p.y += p.vy;
    p.vx *= 0.995;
    p.rotation += p.spin;
    p.life -= 1;
    fx.save();
    fx.globalAlpha = Math.min(1, p.life / (p.max * 0.3));
    fx.translate(p.x, p.y);
    fx.rotate(p.rotation);
    fx.fillStyle = p.color;
    if (p.round) {
      fx.beginPath();
      fx.arc(0, 0, p.size / 2, 0, Math.PI * 2);
      fx.fill();
    } else {
      fx.fillRect(-p.size / 2, -p.size / 3, p.size, p.size * 0.66);
    }
    fx.restore();
  }
  if (particles.length) requestAnimationFrame(stepFx);
  else { fxRunning = false; fx.clearRect(0, 0, window.innerWidth, window.innerHeight); }
}

/* ======================= small UI effects ======================= */
function bump(el) {
  if (!el) return;
  el.classList.remove('bump');
  void el.offsetWidth;  // restart the animation
  el.classList.add('bump');
}

function setNumber(el, value) {
  const text = String(value);
  if (el.textContent !== text) {
    el.textContent = text;
    bump(el);
  }
}

// Counts a number up (or down) to its new value.
function countTo(el, target) {
  const from = el.dataset.v === undefined ? target : Number(el.dataset.v);
  el.dataset.v = target;
  if (el._frame) cancelAnimationFrame(el._frame);
  if (from === target || reducedMotion()) { el.textContent = target; return; }
  const start = performance.now();
  const duration = 800;
  const tick = (now) => {
    const t = Math.min(1, (now - start) / duration);
    const eased = 1 - Math.pow(1 - t, 3);
    el.textContent = Math.round(from + (target - from) * eased);
    if (t < 1) el._frame = requestAnimationFrame(tick);
  };
  el._frame = requestAnimationFrame(tick);
}

/* ======================= toasts (pop-ups) ======================= */
function toast({ icon, title, sub = '', kind = 'info' }) {
  const box = $('#toasts');
  const el = document.createElement('div');
  el.className = `toast ${kind}`;
  el.innerHTML = `<div class="toast-icon">${icon}</div><div class="toast-text"><div class="toast-title">${esc(title)}</div>${sub ? `<div class="toast-sub">${esc(sub)}</div>` : ''}</div>`;
  box.appendChild(el);
  while (box.children.length > 7) box.removeChild(box.firstChild);

  const remove = () => {
    el.classList.add('out');
    setTimeout(() => el.remove(), 350);
  };
  el.addEventListener('click', remove);
  setTimeout(remove, 4200);
}

// Turns the events sent by the C++ program into pop-ups.
function describeEvents(events) {
  const specs = [];
  for (let i = 0; i < events.length; i++) {
    const e = events[i];
    const next = events[i + 1];
    if (e.type === 'xp' && next && next.type === 'coins') {
      specs.push({ icon: '✨', title: `+${e.amount} XP   +${next.amount} 🪙`, sub: e.text, kind: 'xp', sound: 'coin' });
      i++;
    } else if (e.type === 'xp') {
      specs.push({ icon: '✨', title: `+${e.amount} XP`, sub: e.text, kind: 'xp', sound: 'coin' });
    } else if (e.type === 'coins') {
      specs.push({ icon: '🪙', title: `+${e.amount} coins`, sub: e.text, kind: 'xp', sound: 'coin' });
    } else if (e.type === 'silver') {
      specs.push({ icon: '<span class="flame silver">🔥</span>', title: `Silver streak: ${e.amount} day${e.amount === 1 ? '' : 's'}`, sub: e.text, kind: 'silver', sound: 'streak' });
    } else if (e.type === 'golden') {
      specs.push({ icon: '<span class="flame golden">🔥</span>', title: `Golden streak: ${e.amount} day${e.amount === 1 ? '' : 's'}`, sub: e.text, kind: 'golden', sound: 'golden' });
    } else if (e.type === 'bonus') {
      specs.push({ icon: '🎁', title: e.text, sub: `Bonus: +${e.amount} XP and coins`, kind: 'bonus', sound: 'streak' });
    } else if (e.type === 'achievement') {
      specs.push({ icon: '🏆', title: e.text, sub: 'Top achievement unlocked', kind: 'golden', sound: 'golden' });
    } else if (e.type === 'silver_lost' || e.type === 'golden_lost') {
      specs.push({ icon: '🥀', title: `${e.type === 'silver_lost' ? 'Silver' : 'Golden'} streak lost (${e.amount} days)`, sub: e.text, kind: 'lost', sound: 'lost' });
    } else if (e.type === 'spent') {
      specs.push({ icon: '🎉', title: e.text, sub: `−${e.amount} coins`, kind: 'bonus', sound: 'reward' });
    }
    // "level_up" is shown on its own page, see showEvents
  }
  return specs;
}

function showEvents(events) {
  if (!events || !events.length) return;
  const specs = describeEvents(events);
  let delay = 0;
  let coinSoundPlayed = false;
  for (const spec of specs) {
    const playSound = spec.sound !== 'coin' || !coinSoundPlayed;
    if (spec.sound === 'coin') coinSoundPlayed = true;
    setTimeout(() => {
      toast(spec);
      if (playSound && spec.sound) Sound.play(spec.sound);
    }, delay);
    delay += 420;
  }

  // If there was a level-up, show the congratulation page for the highest new level.
  const levelUps = events.filter((e) => e.type === 'level_up');
  if (levelUps.length) {
    const top = levelUps.reduce((a, b) => (b.amount > a.amount ? b : a));
    setTimeout(() => showLevelUp(top.amount, top.text), Math.min(delay + 900, 3200));
  }
}

function notify(icon, title, sub, kind = 'info') {
  toast({ icon, title, sub, kind });
}

/* ======================= talking to the C++ program ======================= */
async function api(method, url, body) {
  try {
    const response = await fetch(url, {
      method,
      headers: { 'Content-Type': 'application/json' },
      body: body === undefined ? undefined : JSON.stringify(body),
    });
    return await response.json();
  } catch (error) {
    return { ok: false, error: 'Cannot reach the SmallWins program. Is its window still open?' };
  }
}

// Sends an action, then redraws everything from the new state and shows the pop-ups.
async function act(method, url, body) {
  const result = await api(method, url, body);
  if (result.state) {
    state = result.state;
    renderAll();
  }
  if (result.events) showEvents(result.events);
  if (!result.ok) {
    notify('⚠️', result.error || 'Something went wrong', '', 'error');
    Sound.play('error');
  }
  return result;
}

/* ======================= drawing the page ======================= */
function greeting() {
  const hour = new Date().getHours();
  if (hour < 12) return 'Good morning ☀️';
  if (hour < 18) return 'Good afternoon 🌤️';
  return 'Good evening 🌙';
}

function renderAll() {
  if (!state) return;
  renderProfile();
  renderHabits();
  renderRewards();
}

function renderProfile() {
  const p = state.player;
  $('#greet').textContent = greeting();
  $('#date-line').textContent = new Date(state.today + 'T12:00:00').toLocaleDateString('en-GB', { weekday: 'long', day: 'numeric', month: 'long' });

  const badge = $('#lvl-num');
  const previousLevel = Number(badge.dataset.level || p.level);
  badge.textContent = p.level;
  badge.dataset.level = p.level;
  if (p.level > previousLevel) bump($('.level-badge'));
  $('#lvl-title').textContent = p.title;

  const atMax = p.nextLevelXp < 0;
  const span = Math.max(1, p.nextLevelXp - p.levelStartXp);
  const percent = atMax ? 100 : Math.max(0, Math.min(100, ((p.xp - p.levelStartXp) / span) * 100));
  $('#xp-fill').style.width = percent + '%';
  countTo($('#xp-now'), p.xp);
  $('#xp-goal').textContent = atMax ? ' XP · top level' : ` / ${p.nextLevelXp} XP`;
  $('#xp-left').textContent = atMax ? 'You reached the top!' : `${p.nextLevelXp - p.xp} XP to level ${p.level + 1}`;

  setNumber($('#silver'), p.silverStreak);
  setNumber($('#golden'), p.goldenStreak);
  $('#best-silver').textContent = p.bestSilver;
  $('#best-golden').textContent = p.bestGolden;
  countTo($('#coins'), p.coins);
  countTo($('#top-coins'), p.coins);
  countTo($('#shop-coins'), p.coins);

  const due = state.todayDue;
  const done = state.todayDone;
  const circumference = 2 * Math.PI * 26;
  const ring = $('#ring-fg');
  ring.style.strokeDasharray = circumference;
  ring.style.strokeDashoffset = circumference * (1 - (due ? done / due : 0));
  $('#ring-text').textContent = due ? `${done}/${due}` : '–';
  $('#today-line').textContent = due ? (done === due ? 'All done!' : `${done} of ${due}`) : 'Rest day';
  $('#today-sub').textContent = due ? (done === due ? 'Golden day earned' : 'habits completed') : 'Nothing due today';
}

function habitRank(h) {
  if (h.dueToday && !h.doneToday) return 0;  // to do
  if (h.dueToday) return 1;                  // done
  return 2;                                  // not today
}

function habitCardHtml(h, index) {
  const classes = ['habit'];
  if (h.dueToday && h.doneToday) classes.push('done');
  if (!h.dueToday) classes.push('off');

  const dots = DAY_LETTER.map((letter, i) =>
    `<span class="dot ${h.days[i] ? 'on' : ''} ${i === state.weekday ? 'today' : ''}">${letter}</span>`).join('');

  let action;
  if (h.dueToday && h.doneToday) action = '<div class="done-badge">✓ Done</div>';
  else if (h.dueToday) action = `<button class="btn-complete" data-complete="${h.id}">Complete</button>`;
  else action = `<div class="next-due">${h.movedAway ? 'Moved to tomorrow' : 'Next: ' + esc(h.nextDue)}</div>`;

  return `
    <article class="${classes.join(' ')}" data-id="${h.id}" style="--i:${index}">
      <div class="habit-icon">${esc(h.icon || DEFAULT_ICON)}</div>
      <div class="habit-body">
        <div class="habit-name">${esc(h.name)}</div>
        <div class="habit-meta">
          <span class="pill diff-${h.difficulty}">${esc(h.difficultyName)} · +${h.points} XP</span>
          ${h.movedHere ? '<span class="pill moved">Moved from yesterday</span>' : ''}
          ${h.movedAway ? '<span class="pill moved">Moved to tomorrow</span>' : ''}
        </div>
        <div class="dots">${dots}</div>
      </div>
      <div class="habit-action">${action}</div>
    </article>`;
}

function renderHabits() {
  const list = $('#habit-list');
  if (!state.habits.length) {
    list.innerHTML = `
      <div class="empty">
        <div class="empty-emoji">🌱</div>
        <h3>Plant your first habit</h3>
        <p>Small steps add up. Create a habit and start earning XP and coins.</p>
        <button class="btn-primary" data-action="add-habit">+ New habit</button>
      </div>`;
    return;
  }
  const habits = state.habits.slice().sort((a, b) => habitRank(a) - habitRank(b) || a.id - b.id);
  list.classList.toggle('animate-in', firstHabitRender);
  firstHabitRender = false;
  list.innerHTML = habits.map(habitCardHtml).join('');
}

function renderRewards() {
  const list = $('#reward-list');
  if (!state.rewards.length) {
    list.innerHTML = `
      <div class="empty" style="grid-column: 1 / -1">
        <div class="empty-emoji">🎁</div>
        <h3>What would make you smile?</h3>
        <p>Add a reward, like a cake, a movie night or new shoes, and set what it costs.</p>
        <button class="btn-primary" data-action="add-reward">+ New reward</button>
      </div>`;
    return;
  }
  const coins = state.player.coins;
  list.innerHTML = state.rewards.map((r) => {
    const affordable = coins >= r.cost;
    const photo = r.photo
      ? `<div class="reward-photo" style="background-image:url('${esc(r.photo)}')"></div>`
      : '<div class="reward-photo placeholder">🎁</div>';
    const effort = r.perfectDays !== null && r.perfectDays !== undefined ? `≈ ${r.perfectDays} perfect days` : '';
    return `
      <article class="reward" data-reward="${r.id}">
        ${photo}
        <div class="reward-body">
          <h3>${esc(r.name)}</h3>
          ${r.description ? `<p class="reward-desc">${esc(r.description)}</p>` : ''}
          <div class="reward-meta"><span class="price">🪙 ${r.cost}</span><span class="effort">${effort}</span>${r.timesBought ? `<span class="effort">· bought ${r.timesBought}×</span>` : ''}</div>
        </div>
        <div class="reward-foot">
          <button class="btn-buy" data-buy="${r.id}" ${affordable ? '' : 'disabled'}>Buy</button>
          ${affordable ? '' : `<span class="need-more">${r.cost - coins} more coins</span>`}
          <button class="icon-btn danger" data-delete-reward="${r.id}" title="Delete reward" aria-label="Delete reward">🗑️</button>
        </div>
      </article>`;
  }).join('');
}

function setTab(name) {
  activeTab = name;
  $('#view-habits').hidden = name !== 'habits';
  $('#view-rewards').hidden = name !== 'rewards';
  $('#tab-habits').classList.toggle('active', name === 'habits');
  $('#tab-rewards').classList.toggle('active', name === 'rewards');
  window.scrollTo({ top: 0, behavior: 'smooth' });
}

/* ======================= windows (modals) ======================= */
function closeModal() {
  $('#modal-root').innerHTML = '';
  if ($('#levelup').hidden) document.body.classList.remove('locked');
}

function openModal(html) {
  // Every window gets its own fresh layer, so click handlers of an old window can never fire in a new one.
  const host = $('#modal-root');
  host.innerHTML = '';
  const layer = document.createElement('div');
  layer.innerHTML = `<div class="backdrop"></div><div class="modal-wrap"><div class="modal" role="dialog" aria-modal="true">${html}</div></div>`;
  host.appendChild(layer);
  document.body.classList.add('locked');
  $('.backdrop', layer).addEventListener('click', closeModal);
  $('.modal-wrap', layer).addEventListener('click', (e) => { if (e.target.classList.contains('modal-wrap')) closeModal(); });
  return layer;
}

function shakeModal() {
  const modal = $('#modal-root .modal');
  if (!modal) return;
  modal.classList.remove('shake');
  void modal.offsetWidth;
  modal.classList.add('shake');
}

function confirmDialog({ title, text, okLabel = 'Confirm', icon = '❓', danger = false }) {
  return new Promise((resolve) => {
    const root = $('#confirm-root');
    root.innerHTML = `
      <div class="backdrop confirm-backdrop"></div>
      <div class="modal-wrap"><div class="modal small" role="alertdialog">
        <div class="modal-emoji">${icon}</div>
        <h2>${esc(title)}</h2>
        <p class="muted">${esc(text)}</p>
        <div class="modal-actions center">
          <button class="btn-ghost" data-cancel>Cancel</button>
          <button class="${danger ? 'btn-danger' : 'btn-primary'}" data-ok>${esc(okLabel)}</button>
        </div>
      </div></div>`;
    const finish = (value) => {
      root.innerHTML = '';
      document.removeEventListener('keydown', onKey, true);
      resolve(value);
    };
    const onKey = (e) => {
      if (e.key === 'Escape') { e.stopPropagation(); finish(false); }
    };
    document.addEventListener('keydown', onKey, true);
    $('[data-cancel]', root).addEventListener('click', () => finish(false));
    $('[data-ok]', root).addEventListener('click', () => finish(true));
    $('.confirm-backdrop', root).addEventListener('click', () => finish(false));
  });
}

/* ---------- habit window (add / edit / delete / move) ---------- */
function openHabitModal(habit) {
  const editing = !!habit;
  let icon = editing ? (habit.icon || DEFAULT_ICON) : DEFAULT_ICON;
  let difficulty = editing ? habit.difficulty : 1;
  let days = editing ? habit.days.map(Boolean) : PRESETS.weekdays.map(Boolean);

  const root = openModal(`
    <h2>${editing ? 'Edit habit' : 'New habit'}</h2>
    <div class="name-row">
      <div class="icon-preview" id="hm-preview">${esc(icon)}</div>
      <input class="text-input" id="hm-name" maxlength="100" placeholder="e.g. Read 20 pages" value="${editing ? esc(habit.name) : ''}">
    </div>

    <div class="field-label">Icon</div>
    <div class="emoji-grid">${EMOJIS.map((e) => `<button type="button" class="emoji" data-emoji="${esc(e)}">${e}</button>`).join('')}</div>

    <div class="field-label">Difficulty</div>
    <div class="seg">${DIFFICULTIES.map((d) => `<button type="button" class="seg-btn" data-diff="${d.value}">${d.label}<small>+${d.xp} XP</small></button>`).join('')}</div>

    <div class="field-label">Days</div>
    <div class="presets">
      <button type="button" class="preset" data-preset="weekdays">Weekdays</button>
      <button type="button" class="preset" data-preset="weekend">Weekend</button>
      <button type="button" class="preset" data-preset="everyday">Every day</button>
    </div>
    <div class="day-blocks">${DAY_SHORT.map((d, i) => `<button type="button" class="day-block" data-day="${i}">${d}</button>`).join('')}</div>

    <div class="modal-actions">
      ${editing ? '<button type="button" class="btn-danger" data-delete>Delete</button>' : ''}
      ${editing && habit.canPostpone ? '<button type="button" class="btn-ghost" data-postpone>Move to tomorrow</button>' : ''}
      <span class="spacer"></span>
      <button type="button" class="btn-ghost" data-cancel>Cancel</button>
      <button type="button" class="btn-primary" data-save>${editing ? 'Save' : 'Add habit'}</button>
    </div>`);

  const sync = () => {
    $$('.emoji', root).forEach((b) => b.classList.toggle('on', b.dataset.emoji === icon));
    $$('.seg-btn', root).forEach((b) => b.classList.toggle('on', Number(b.dataset.diff) === difficulty));
    $$('.day-block', root).forEach((b, i) => b.classList.toggle('on', days[i]));
    $$('.preset', root).forEach((b) => {
      const preset = PRESETS[b.dataset.preset];
      b.classList.toggle('on', preset.every((v, i) => !!v === days[i]));
    });
    $('#hm-preview', root).textContent = icon;
  };
  sync();

  root.addEventListener('click', async (event) => {
    const t = event.target.closest('button');
    if (!t) return;
    if (t.dataset.emoji) { icon = t.dataset.emoji; Sound.play('pop'); sync(); }
    else if (t.dataset.diff) { difficulty = Number(t.dataset.diff); Sound.play('pop'); sync(); }
    else if (t.dataset.day !== undefined) { days[Number(t.dataset.day)] = !days[Number(t.dataset.day)]; sync(); }
    else if (t.dataset.preset) { days = PRESETS[t.dataset.preset].map(Boolean); sync(); }
    else if (t.dataset.cancel !== undefined) closeModal();
    else if (t.dataset.save !== undefined) await saveHabit();
    else if (t.dataset.delete !== undefined) {
      const ok = await confirmDialog({ title: 'Delete this habit?', text: `"${habit.name}" will be removed. Your XP and streaks stay.`, okLabel: 'Delete', icon: '🗑️', danger: true });
      if (!ok) return;
      const result = await act('DELETE', `/api/habits/${habit.id}`);
      if (result.ok) { closeModal(); notify('🗑️', 'Habit deleted', habit.name); }
    } else if (t.dataset.postpone !== undefined) {
      const result = await act('POST', `/api/habits/${habit.id}/postpone`);
      if (result.ok) {
        closeModal();
        notify('📅', 'Moved to tomorrow', 'Do it tomorrow to keep your golden streak.');
      }
    }
  });

  $('#hm-name', root).addEventListener('keydown', (e) => { if (e.key === 'Enter') saveHabit(); });
  if (!editing) setTimeout(() => $('#hm-name', root).focus(), 50);

  async function saveHabit() {
    const name = $('#hm-name', root).value.trim();
    if (!name) { shakeModal(); notify('✏️', 'Give your habit a name', '', 'error'); return; }
    if (!days.some(Boolean)) { shakeModal(); notify('📅', 'Choose at least one day', '', 'error'); return; }
    const payload = { name, icon, difficulty, days: days.map((on, i) => (on ? i + 1 : 0)).filter(Boolean) };
    const result = editing
      ? await act('PUT', `/api/habits/${habit.id}`, payload)
      : await act('POST', '/api/habits', payload);
    if (result.ok) {
      closeModal();
      Sound.play('pop');
      notify(icon, editing ? 'Habit updated' : 'Habit added', name);
      if (!editing) burst(window.innerWidth / 2, window.innerHeight / 3, 22);
    }
  }
}

/* ---------- reward window (add) ---------- */
function fileToJpegDataUrl(file, maxSize = 640) {
  return new Promise((resolve, reject) => {
    const url = URL.createObjectURL(file);
    const img = new Image();
    img.onload = () => {
      const scale = Math.min(1, maxSize / Math.max(img.width, img.height));
      const width = Math.max(1, Math.round(img.width * scale));
      const height = Math.max(1, Math.round(img.height * scale));
      const canvas = document.createElement('canvas');
      canvas.width = width;
      canvas.height = height;
      const g = canvas.getContext('2d');
      g.fillStyle = '#ffffff';
      g.fillRect(0, 0, width, height);
      g.drawImage(img, 0, 0, width, height);
      URL.revokeObjectURL(url);
      resolve(canvas.toDataURL('image/jpeg', 0.85));
    };
    img.onerror = () => { URL.revokeObjectURL(url); reject(new Error('That file is not an image.')); };
    img.src = url;
  });
}

function openRewardModal() {
  const income = state.perfectDayIncome;
  let photoData = '';

  const priceHelper = income > 0 ? `
    <div class="field-label">Price</div>
    <div class="helper-box">On a perfect day you earn about <b>${income} coins</b>. How many perfect days of effort should this reward cost?</div>
    <div class="chips">
      <button type="button" class="chip" data-days="2">Small treat · 2 days</button>
      <button type="button" class="chip" data-days="7">Medium · 7 days</button>
      <button type="button" class="chip" data-days="25">Big · 25 days</button>
    </div>
    <div class="two-cols">
      <div><div class="field-label" style="margin-top:8px">Days of effort</div><input class="text-input" id="rm-days" type="number" min="0" max="365" placeholder="e.g. 5"></div>
      <div><div class="field-label" style="margin-top:8px">Price in coins</div><input class="text-input" id="rm-cost" type="number" min="1" max="1000000" placeholder="e.g. 100"></div>
    </div>
    <div class="warn" id="rm-warn"></div>`
    : `
    <div class="field-label">Price</div>
    <div class="helper-box">Add some habits first and I can suggest prices in "days of effort". For now, type the price in coins.</div>
    <div class="field-label" style="margin-top:12px">Price in coins</div>
    <input class="text-input" id="rm-cost" type="number" min="1" max="1000000" placeholder="e.g. 100">`;

  const root = openModal(`
    <h2>New reward</h2>
    <div class="field-label" style="margin-top:0">Name</div>
    <input class="text-input" id="rm-name" maxlength="100" placeholder="e.g. A slice of cake">
    <div class="field-label">Description (optional)</div>
    <textarea class="text-area" id="rm-desc" maxlength="500" placeholder="Why would this make you happy?"></textarea>
    <div class="field-label">Photo (optional)</div>
    <div class="photo-drop">
      <div class="photo-preview" id="rm-preview">🎁</div>
      <div>
        <button type="button" class="btn-ghost" id="rm-pick">Choose a photo</button>
        <div class="muted small" id="rm-photo-name" style="margin-top:6px">From your computer</div>
      </div>
      <input type="file" id="rm-file" accept="image/*" hidden>
    </div>
    ${priceHelper}
    <div class="modal-actions">
      <span class="spacer"></span>
      <button type="button" class="btn-ghost" data-cancel>Cancel</button>
      <button type="button" class="btn-primary" data-save>Add reward</button>
    </div>`);

  const daysInput = $('#rm-days', root);
  const costInput = $('#rm-cost', root);
  const warn = $('#rm-warn', root);

  function updateWarning() {
    if (!warn) return;
    const cost = parseInt(costInput.value, 10);
    if (!cost || !income) { warn.textContent = ''; return; }
    const effort = cost / income;
    if (effort < 1) warn.textContent = 'That is less than one perfect day of effort, so it may be too easy.';
    else if (effort > 60) warn.textContent = 'That needs more than 60 perfect days, so it may feel too far away.';
    else warn.textContent = `That is about ${effort.toFixed(1)} perfect days of effort.`;
  }

  function setDays(value) {
    daysInput.value = value;
    costInput.value = value > 0 ? value * income : '';
    updateWarning();
  }

  if (daysInput) {
    daysInput.addEventListener('input', () => setDays(Math.max(0, parseInt(daysInput.value, 10) || 0)));
    $$('.chip', root).forEach((chip) => chip.addEventListener('click', () => { setDays(Number(chip.dataset.days)); Sound.play('pop'); }));
  }
  if (costInput) {
    costInput.addEventListener('input', () => {
      if (daysInput) {
        const cost = parseInt(costInput.value, 10) || 0;
        daysInput.value = income && cost && cost % income === 0 ? cost / income : '';
      }
      updateWarning();
    });
  }

  $('#rm-pick', root).addEventListener('click', () => $('#rm-file', root).click());
  $('#rm-file', root).addEventListener('change', async (event) => {
    const file = event.target.files[0];
    if (!file) return;
    try {
      photoData = await fileToJpegDataUrl(file);
      const preview = $('#rm-preview', root);
      preview.style.backgroundImage = `url('${photoData}')`;
      preview.textContent = '';
      $('#rm-photo-name', root).textContent = file.name;
    } catch (error) {
      photoData = '';
      notify('⚠️', error.message, '', 'error');
    }
  });

  root.addEventListener('click', async (event) => {
    const t = event.target.closest('button');
    if (!t) return;
    if (t.dataset.cancel !== undefined) closeModal();
    if (t.dataset.save !== undefined) {
      const name = $('#rm-name', root).value.trim();
      const cost = parseInt(costInput.value, 10);
      if (!name) { shakeModal(); notify('✏️', 'Give your reward a name', '', 'error'); return; }
      if (!cost || cost < 1) { shakeModal(); notify('🪙', 'Set a price in coins', '', 'error'); return; }
      const result = await act('POST', '/api/rewards', { name, description: $('#rm-desc', root).value.trim(), cost, photo: photoData });
      if (result.ok) {
        closeModal();
        Sound.play('reward');
        notify('🎁', 'Reward added', `${name} · ${cost} coins`);
        burst(window.innerWidth / 2, window.innerHeight / 3, 24);
      }
    }
  });
  setTimeout(() => $('#rm-name', root).focus(), 50);
}

/* ======================= level-up page ======================= */
function showLevelUp(level, title) {
  const page = $('#levelup');
  $('#lu-num').textContent = level;
  $('#lu-title').textContent = title;
  $('#lu-message').textContent = LEVEL_MESSAGES[level] || 'Your dedication has carried you further. Well done.';
  closeModal();
  page.hidden = false;
  document.body.classList.add('locked');
  void page.offsetWidth;
  page.classList.add('show');
  Sound.play('levelup');
  rain(150);
  setTimeout(() => rain(70), 1600);
}

function hideLevelUp() {
  const page = $('#levelup');
  page.classList.remove('show');
  setTimeout(() => { page.hidden = true; document.body.classList.remove('locked'); }, 500);
  setTab('habits');  // "main menu" = the habits page
}

/* ======================= wiring ======================= */
function init() {
  $$('.tab').forEach((tab) => tab.addEventListener('click', () => { Sound.play('pop'); setTab(tab.dataset.tab); }));

  const muteButton = $('#mute');
  const updateMute = () => { muteButton.textContent = Sound.isMuted() ? '🔇' : '🔊'; };
  muteButton.addEventListener('click', () => { Sound.toggle(); updateMute(); });
  updateMute();

  $('#add-habit').addEventListener('click', () => openHabitModal(null));
  $('#add-reward').addEventListener('click', () => openRewardModal());
  $('#lu-back').addEventListener('click', hideLevelUp);

  // One listener for the whole habit list: "Complete" button, or tap a card to edit.
  $('#habit-list').addEventListener('click', async (event) => {
    if (event.target.closest('[data-action="add-habit"]')) { openHabitModal(null); return; }

    const completeButton = event.target.closest('[data-complete]');
    if (completeButton) {
      const id = Number(completeButton.dataset.complete);
      const rect = completeButton.getBoundingClientRect();
      completeButton.disabled = true;
      Sound.play('complete');
      const result = await act('POST', `/api/habits/${id}/complete`);
      if (result.ok) {
        burst(rect.left + rect.width / 2, rect.top + rect.height / 2, 34);
        const card = $(`.habit[data-id="${id}"]`);
        if (card) { card.classList.add('pop'); }
      }
      return;
    }

    const card = event.target.closest('.habit');
    if (card && state) {
      const habit = state.habits.find((h) => h.id === Number(card.dataset.id));
      if (habit) openHabitModal(habit);
    }
  });

  $('#reward-list').addEventListener('click', async (event) => {
    if (event.target.closest('[data-action="add-reward"]')) { openRewardModal(); return; }

    const buyButton = event.target.closest('[data-buy]');
    if (buyButton && state) {
      const reward = state.rewards.find((r) => r.id === Number(buyButton.dataset.buy));
      if (!reward) return;
      const ok = await confirmDialog({ title: 'Treat yourself?', text: `Spend ${reward.cost} coins on "${reward.name}"?`, okLabel: 'Yes, I earned it', icon: '🎁' });
      if (!ok) return;
      const result = await act('POST', `/api/rewards/${reward.id}/buy`);
      if (result.ok) burst(window.innerWidth / 2, window.innerHeight / 2.5, 60);
      return;
    }

    const deleteButton = event.target.closest('[data-delete-reward]');
    if (deleteButton && state) {
      const reward = state.rewards.find((r) => r.id === Number(deleteButton.dataset.deleteReward));
      if (!reward) return;
      const ok = await confirmDialog({ title: 'Delete this reward?', text: `"${reward.name}" will be removed from the shop.`, okLabel: 'Delete', icon: '🗑️', danger: true });
      if (!ok) return;
      const result = await act('DELETE', `/api/rewards/${reward.id}`);
      if (result.ok) notify('🗑️', 'Reward deleted', reward.name);
    }
  });

  document.addEventListener('keydown', (event) => {
    if (event.key !== 'Escape') return;
    if (!$('#levelup').hidden) hideLevelUp();
    else closeModal();
  });

  // When you come back to this tab (maybe after midnight), refresh everything.
  document.addEventListener('visibilitychange', () => { if (!document.hidden) act('GET', '/api/state'); });

  act('GET', '/api/state');
}

init();
