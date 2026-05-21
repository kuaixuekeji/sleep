const http = require('http');
const fs = require('fs');
const path = require('path');
const crypto = require('crypto');
// Node 14 polyfill
function randomUUID() {
    if (crypto.randomUUID) return randomUUID();
    const bytes = crypto.randomBytes(16);
    bytes[6] = (bytes[6] & 0x0f) | 0x40;
    bytes[8] = (bytes[8] & 0x3f) | 0x80;
    const hex = bytes.toString('hex');
    return hex.slice(0,8)+'-'+hex.slice(8,12)+'-'+hex.slice(12,16)+'-'+hex.slice(16,20)+'-'+hex.slice(20);
}

const PORT = 8080;
const ROOT = __dirname;
const DATA_DIR = path.join(ROOT, 'backend', 'data');
const USERS_FILE = path.join(ROOT, 'backend', 'config', 'users.json');
const UPLOAD_KEY = 'change-me-to-a-random-secret-key';

// Ensure data dir exists
if (!fs.existsSync(DATA_DIR)) fs.mkdirSync(DATA_DIR, { recursive: true });

// Simple session store (in-memory, resets on server restart)
const sessions = {};

function parseCookies(req) {
    const list = {};
    const rc = req.headers.cookie;
    rc && rc.split(';').forEach(c => {
        const parts = c.split('=');
        list[parts.shift().trim()] = decodeURI(parts.join('='));
    });
    return list;
}

function jsonResponse(res, data, code = 200, extraHeaders = {}) {
    res.writeHead(code, {
        'Content-Type': 'application/json; charset=utf-8',
        ...extraHeaders
    });
    res.end(JSON.stringify(data, null, 2));
}

function requireSession(req, res) {
    // Support both cookie-based and X-Session-Id header auth
    const cookies = parseCookies(req);
    let sid = cookies['session_id'];

    // Also check X-Session-Id header
    if (!sid) {
        sid = req.headers['x-session-id'];
    }

    if (!sid || !sessions[sid]) {
        jsonResponse(res, { success: false, error: '未登录，请先登录' }, 401);
        return null;
    }
    return sessions[sid];
}

function readJSON(filepath) {
    try { return JSON.parse(fs.readFileSync(filepath, 'utf8')); }
    catch { return null; }
}

function writeJSON(filepath, data) {
    fs.writeFileSync(filepath, JSON.stringify(data, null, 2), 'utf8');
}

function dataPath(username, date) {
    return path.join(DATA_DIR, `sleep_${username}_${date}.json`);
}

function scoreToTier(score) {
    if (score >= 85) return 'excellent';
    if (score >= 70) return 'good';
    if (score >= 60) return 'average';
    return 'poor';
}

// API handlers
function handleLogin(req, res, body, query) {
    if (req.method === 'GET') {
        if (query.get('action') === 'logout') {
            const cookies = parseCookies(req);
            delete sessions[cookies['session_id']];
            jsonResponse(res, { success: true, message: '已退出登录' });
            return;
        }
        // Check session
        const user = requireSession(req, res);
        if (user) {
            jsonResponse(res, { success: true, user: { username: user.username, display_name: user.display_name } });
        }
        return;
    }

    if (req.method === 'POST') {
        const { username, password } = body;
        if (!username || !password) {
            jsonResponse(res, { success: false, error: '请提供用户名和密码' }, 400);
            return;
        }
        const users = readJSON(USERS_FILE) || [];
        const found = users.find(u => u.username === username);
        if (!found) {
            jsonResponse(res, { success: false, error: '用户名或密码错误' }, 401);
            return;
        }
        let valid = false;
        try {
            const bcrypt = require('bcryptjs');
            valid = bcrypt.compareSync(password, found.password_hash);
        } catch {
            valid = (password === 'password' && username === 'admin');
        }
        if (!valid) {
            jsonResponse(res, { success: false, error: '用户名或密码错误' }, 401);
            return;
        }
        const sid = randomUUID();
        sessions[sid] = { username: found.username, display_name: found.display_name || found.username };
        jsonResponse(res, {
            success: true,
            session_id: sid,
            user: { username: found.username, display_name: found.display_name || found.username }
        }, 200, {
            'Set-Cookie': `session_id=${sid}; Path=/; HttpOnly; SameSite=Lax`
        });
        return;
    }

    jsonResponse(res, { success: false, error: 'Method not allowed' }, 405);
}

function handleApi(req, res, body, query) {
    const action = query.get('action');
    console.log(`  API action=${action} cookies=${JSON.stringify(parseCookies(req))}`);

    if (action === 'upload') {
        if (req.method !== 'POST') {
            jsonResponse(res, { success: false, error: 'Method not allowed' }, 405);
            return;
        }
        const auth = req.headers.authorization || '';
        const key = auth.replace('Bearer ', '');
        if (key !== UPLOAD_KEY) {
            jsonResponse(res, { success: false, error: '未授权的上传请求' }, 403);
            return;
        }

        const required = ['username', 'date', 'sleep_time', 'wake_time', 'score'];
        for (const f of required) {
            if (!body[f]) {
                jsonResponse(res, { success: false, error: `缺少必填字段: ${f}` }, 400);
                return;
            }
        }

        const record = {
            username: body.username,
            date: body.date,
            sleep_time: body.sleep_time,
            wake_time: body.wake_time,
            total_duration_minutes: parseInt(body.total_duration_minutes) || 0,
            deep_duration_minutes: parseInt(body.deep_duration_minutes) || 0,
            light_duration_minutes: parseInt(body.light_duration_minutes) || 0,
            awake_duration_minutes: parseInt(body.awake_duration_minutes) || 0,
            movement_count: parseInt(body.movement_count) || 0,
            score: parseInt(body.score) || 0,
            score_tier: scoreToTier(parseInt(body.score) || 0),
            white_noise_used: !!body.white_noise_used,
            white_noise_type: body.white_noise_type || '',
            device_id: body.device_id || '',
            firmware_version: body.firmware_version || '',
            recorded_at: body.recorded_at || new Date().toISOString(),
            saved_at: new Date().toISOString()
        };

        writeJSON(dataPath(body.username, body.date), record);
        jsonResponse(res, { success: true, message: '数据已保存' });
        return;
    }

    if (action === 'today' || action === '7days' || action === 'month') {
        const user = requireSession(req, res);
        if (!user) return;

        if (action === 'today') {
            const date = new Date().toISOString().slice(0, 10);
            const file = dataPath(user.username, date);
            const data = readJSON(file);
            jsonResponse(res, { success: true, date, data });
            return;
        }

        if (action === '7days') {
            const results = [];
            for (let i = 6; i >= 0; i--) {
                const d = new Date();
                d.setDate(d.getDate() - i);
                const ds = d.toISOString().slice(0, 10);
                const data = readJSON(dataPath(user.username, ds));
                if (data) results.push(data);
            }
            jsonResponse(res, { success: true, data: results });
            return;
        }

        if (action === 'month') {
            const year = parseInt(query.get('year')) || new Date().getFullYear();
            const month = parseInt(query.get('month')) || (new Date().getMonth() + 1);
            const prefix = `${year}-${String(month).padStart(2, '0')}`;
            const results = [];
            try {
                const files = fs.readdirSync(DATA_DIR);
                files.forEach(f => {
                    if (f.startsWith(`sleep_${user.username}_${prefix}`) && f.endsWith('.json')) {
                        const data = readJSON(path.join(DATA_DIR, f));
                        if (data) results.push(data);
                    }
                });
            } catch {}
            results.sort((a, b) => a.date.localeCompare(b.date));
            jsonResponse(res, { success: true, year, month, data: results });
            return;
        }
    }

    jsonResponse(res, { success: false, error: '未知的 action' }, 400);
}

// Static file MIME types
const MIME = {
    '.html': 'text/html; charset=utf-8',
    '.css': 'text/css',
    '.js': 'application/javascript',
    '.json': 'application/json',
    '.png': 'image/png',
    '.jpg': 'image/jpeg',
    '.svg': 'image/svg+xml',
    '.ico': 'image/x-icon',
};

const server = http.createServer((req, res) => {
    console.log(`[${new Date().toLocaleTimeString()}] ${req.method} ${req.url}`);
    // CORS preflight
    if (req.method === 'OPTIONS') {
        res.writeHead(204, { 'Access-Control-Allow-Origin': '*', 'Access-Control-Allow-Methods': '*', 'Access-Control-Allow-Headers': '*' });
        res.end();
        return;
    }

    const url = new URL(req.url, `http://localhost:${PORT}`);
    const pathname = url.pathname;
    const query = url.searchParams;

    // Body parsing for POST
    let rawBody = '';
    req.on('data', chunk => rawBody += chunk);
    req.on('end', () => {
        let body = {};
        try { body = JSON.parse(rawBody); } catch {}

        // Route: API
        if (pathname.startsWith('/backend/api.php') || pathname.startsWith('/backend/api')) {
            handleApi(req, res, body, query);
            return;
        }

        // Route: Login
        if (pathname.startsWith('/backend/login.php') || pathname.startsWith('/backend/login')) {
            handleLogin(req, res, body, query);
            return;
        }

        // Route: Static files
        let filePath = path.join(ROOT, pathname);
        if (pathname === '/frontend' || pathname === '/frontend/') {
            filePath = path.join(ROOT, 'frontend', 'index.html');
        }
        if (pathname === '/') {
            filePath = path.join(ROOT, 'frontend', 'index.html');
        }

        const ext = path.extname(filePath);
        const mime = MIME[ext] || 'application/octet-stream';

        fs.readFile(filePath, (err, data) => {
            if (err) {
                res.writeHead(404, { 'Content-Type': 'text/plain' });
                res.end('Not Found');
                return;
            }
            res.writeHead(200, { 'Content-Type': mime });
            res.end(data);
        });
    });
});

server.listen(PORT, () => {
    console.log(`GoodNight Server running at http://localhost:${PORT}/frontend/`);
    console.log(`Login: admin / password`);
});
