/* shared.js — auth guard + nav helpers */
const API = 'http://localhost:8080';

function requireAuth() {
  const u = localStorage.getItem('user');
  if (!u) { location.href = 'login.html'; return null; }
  return JSON.parse(u);
}

function logout() {
  localStorage.removeItem('user');
  location.href = 'login.html';
}

function fmt(n) {
  return Number(n).toLocaleString('vi-VN') + ' ₫';
}

async function apiFetch(path, opts={}) {
  const r = await fetch(API + path, {
    headers: {'Content-Type': 'application/json'},
    ...opts
  });
  return r.json();
}
