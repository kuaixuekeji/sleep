const API_BASE = '../backend';

// In-memory session token (set after login)
let sessionToken = null;

function authHeaders() {
    const h = { 'Content-Type': 'application/json' };
    if (sessionToken) {
        h['X-Session-Id'] = sessionToken;
    }
    return h;
}

const api = {
    async login(username, password) {
        const res = await fetch(`${API_BASE}/login.php`, {
            method: 'POST',
            headers: { 'Content-Type': 'application/json' },
            body: JSON.stringify({ username, password })
        });
        const data = await res.json();
        if (data.success && data.session_id) {
            sessionToken = data.session_id;
        }
        return data;
    },

    async checkSession() {
        const res = await fetch(`${API_BASE}/login.php`, {
            headers: authHeaders()
        });
        return res.json();
    },

    async logout() {
        const res = await fetch(`${API_BASE}/login.php?action=logout`, {
            headers: authHeaders()
        });
        sessionToken = null;
        return res.json();
    },

    async fetchToday() {
        const res = await fetch(`${API_BASE}/api.php?action=today`, {
            headers: authHeaders()
        });
        if (res.status === 401) {
            return { success: false, unauthorized: true, error: '未登录' };
        }
        return res.json();
    },

    async fetch7Days() {
        const res = await fetch(`${API_BASE}/api.php?action=7days`, {
            headers: authHeaders()
        });
        if (res.status === 401) {
            return { success: false, unauthorized: true, error: '未登录' };
        }
        return res.json();
    },

    async fetchMonth(year, month) {
        const res = await fetch(`${API_BASE}/api.php?action=month&year=${year}&month=${month}`, {
            headers: authHeaders()
        });
        if (res.status === 401) {
            return { success: false, unauthorized: true, error: '未登录' };
        }
        return res.json();
    }
};
