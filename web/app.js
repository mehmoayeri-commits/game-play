// Minimal browser version of the UI.
// Users and bans stored in localStorage for simplicity.

const STORAGE_USERS = 'gp_users_v1';
const STORAGE_BANS = 'gp_bans_v1';

// Admin credentials
const ADMIN_NAME = 'GP OWNER';
const ADMIN_PASS = 'voet5bal'; // stored only in code for this prototype

function loadUsers(){
  const raw = localStorage.getItem(STORAGE_USERS);
  return raw ? JSON.parse(raw) : {};
}
function saveUsers(users){
  localStorage.setItem(STORAGE_USERS, JSON.stringify(users));
}
function loadBans(){
  const raw = localStorage.getItem(STORAGE_BANS);
  return raw ? JSON.parse(raw) : {};
}
function saveBans(bans){
  localStorage.setItem(STORAGE_BANS, JSON.stringify(bans));
}

function hash(p){ // trivial hash like desktop prototype
  let s='';
  for(let i=0;i<p.length;i++) s+=String.fromCharCode(p.charCodeAt(i)+5);
  return s;
}

// Elements
const loading = document.getElementById('loading');
const auth = document.getElementById('auth');
const home = document.getElementById('home');
const admin = document.getElementById('admin');
const bar = document.getElementById('bar');

let users = loadUsers();
let bans = loadBans();
let current = null;
let signupMode = false;

// Loading screen
function startLoading(){
  loading.classList.remove('hidden');
  auth.classList.add('hidden');
  home.classList.add('hidden');
  admin.classList.add('hidden');
  let pos=0;
  const total=150; // ~15s if 100ms tick
  const t = setInterval(()=>{
	pos++;
	bar.style.width = Math.round((pos/total)*100)+'%';
	if(pos>=total){clearInterval(t); loading.classList.add('hidden'); showAuth();}
  },10); // faster for dev; you can change to 100 for full 15s
}

function showAuth(){
  auth.classList.remove('hidden');
  document.getElementById('username').focus();
}

function showHome(){
  home.classList.remove('hidden');
  admin.classList.add('hidden');
  auth.classList.add('hidden');
  drawAvatar();
}
function showAdmin(){
  admin.classList.remove('hidden');
  home.classList.add('hidden');
  auth.classList.add('hidden');
  refreshAdminList();
}

// Auth UI
const usernameI = document.getElementById('username');
const passwordI = document.getElementById('password');
const confirmI = document.getElementById('confirm');
const submitBtn = document.getElementById('submit');
const toggleBtn = document.getElementById('toggle');
const signupExtra = document.getElementById('signup-extra');
const status = document.getElementById('status');

toggleBtn.onclick = ()=>{ signupMode = !signupMode; document.getElementById('auth-title').textContent = signupMode? 'Sign Up':'Login'; submitBtn.textContent = signupMode? 'Sign Up':'Login'; signupExtra.classList.toggle('hidden', !signupMode); status.textContent=''; }

submitBtn.onclick = ()=>{
  const name = usernameI.value.trim();
  const pass = passwordI.value;
  if(!name||!pass){ status.textContent='Enter username and password'; return; }
  if(signupMode){
	const conf = confirmI.value; if(pass!==conf){ status.textContent='Passwords do not match'; return; }
	if(users[name]){ status.textContent='User exists'; return; }
	const gender = document.querySelector('input[name=gender]:checked').value || 'Boy';
	users[name] = {pw:hash(pass), gender:gender, admin: false};
	saveUsers(users);
	current = name; status.textContent='Account created';
	showHome(); updateName();
	return;
  }
  // login
  // admin check
  if(name===ADMIN_NAME && hash(pass)===hash(ADMIN_PASS)){
	current = name; showAdmin(); return;
  }
  const user = users[name];
  if(!user){ status.textContent='User not found'; return; }
  // ban check
  const ban = bans[name];
  if(ban && ban > Date.now()){ status.textContent='This account is banned'; return; }
  if(user.pw===hash(pass)){
	current = name; updateName(); showHome();
  } else { status.textContent='Invalid password'; }
}

function updateName(){
  document.getElementById('name').textContent = current;
}

// Home avatar & badge
const avatarCanvas = document.getElementById('avatar');
const badgeCanvas = document.getElementById('friendBadge');

function drawAvatar(){
  updateName();
  const ctx = avatarCanvas.getContext('2d');
  ctx.clearRect(0,0,avatarCanvas.width,avatarCanvas.height);
  // circle
  ctx.fillStyle='#c8c8c8'; ctx.beginPath(); ctx.arc(30,30,28,0,Math.PI*2); ctx.fill(); ctx.strokeStyle='#000'; ctx.stroke();
  // tiny stick
  ctx.fillStyle='#000'; ctx.beginPath(); ctx.arc(30,18,4,0,Math.PI*2); ctx.fill();
  ctx.beginPath(); ctx.moveTo(30,22); ctx.lineTo(30,36); ctx.stroke();
  ctx.beginPath(); ctx.moveTo(22,28); ctx.lineTo(38,28); ctx.stroke();
  ctx.beginPath(); ctx.moveTo(30,36); ctx.lineTo(24,46); ctx.stroke(); ctx.beginPath(); ctx.moveTo(30,36); ctx.lineTo(36,46); ctx.stroke();
  if(users[current] && users[current].gender==='Girl'){
	ctx.beginPath(); ctx.moveTo(22,18); ctx.lineTo(18,32); ctx.stroke(); ctx.beginPath(); ctx.moveTo(38,18); ctx.lineTo(42,32); ctx.stroke();
  }
  // badge
  const bctx = badgeCanvas.getContext('2d');
  bctx.clearRect(0,0,badgeCanvas.width,badgeCanvas.height);
  bctx.fillStyle='#6495ED'; bctx.beginPath(); bctx.arc(14,14,13,0,Math.PI*2); bctx.fill();
  bctx.strokeStyle='#000'; bctx.stroke();
  bctx.strokeStyle='#fff'; bctx.lineWidth=2; bctx.beginPath(); bctx.moveTo(6,14); bctx.lineTo(22,14); bctx.moveTo(14,6); bctx.lineTo(14,22); bctx.stroke(); bctx.lineWidth=1;
}

badgeCanvas.addEventListener('click',()=>{ alert('Add friend feature not implemented yet.'); });

// Chat & logout
document.getElementById('chat').onclick = ()=> alert('Chat coming soon');
document.getElementById('logout').onclick = ()=>{ current=null; showAuth(); }

// Admin functions
function refreshAdminList(){
  const sel = document.getElementById('players'); sel.innerHTML='';
  Object.keys(users).forEach(u=>{
	const opt = document.createElement('option');
	const banned = bans[u] && bans[u] > Date.now();
	opt.text = u + (banned? ' [BANNED]':'');
	sel.add(opt);
  });
}

document.getElementById('ban').onclick = ()=>{
  const sel = document.getElementById('players'); if(!sel.selectedIndex && sel.selectedIndex!==0){ alert('Select player'); return; }
  const name = sel.options[sel.selectedIndex].text.split(' ')[0];
  const hours = parseInt(document.getElementById('banhours').value)||24;
  bans[name] = Date.now() + hours*3600*1000; saveBans(bans); refreshAdminList(); alert('Banned '+name);
}

document.getElementById('unban').onclick = ()=>{
  const sel = document.getElementById('players'); if(!sel.selectedIndex && sel.selectedIndex!==0){ alert('Select player'); return; }
  const name = sel.options[sel.selectedIndex].text.split(' ')[0]; delete bans[name]; saveBans(bans); refreshAdminList(); alert('Unbanned '+name);
}

document.getElementById('admin-logout').onclick = ()=>{ current=null; showAuth(); }

// start
startLoading();

// Expose for debugging
window._gp = {users, bans, saveUsers, saveBans};
