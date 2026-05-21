<?php
require_once __DIR__ . '/config/config.php';
require_once __DIR__ . '/helpers/response.php';
require_once __DIR__ . '/helpers/auth.php';

if (session_status() === PHP_SESSION_NONE) {
    session_start();
}

// GET logout
if ($_SERVER['REQUEST_METHOD'] === 'GET') {
    $action = $_GET['action'] ?? '';
    if ($action === 'logout') {
        session_destroy();
        jsonResponse(['success' => true, 'message' => '已退出登录']);
    }
    // Check session status
    if (!empty($_SESSION['user'])) {
        jsonResponse(['success' => true, 'user' => ['username' => $_SESSION['user'], 'display_name' => $_SESSION['display_name'] ?? $_SESSION['user']]]);
    }
    errorResponse('未登录', 401);
}

// POST login
if ($_SERVER['REQUEST_METHOD'] !== 'POST') {
    errorResponse('Method not allowed', 405);
}

$input = json_decode(file_get_contents('php://input'), true);
if (!$input || empty($input['username']) || empty($input['password'])) {
    errorResponse('请提供用户名和密码');
}

$users = json_decode(file_get_contents(USERS_FILE), true);
$found = null;
foreach ($users as $u) {
    if ($u['username'] === $input['username']) {
        $found = $u;
        break;
    }
}

if (!$found || !password_verify($input['password'], $found['password_hash'])) {
    errorResponse('用户名或密码错误', 401);
}

session_regenerate_id(true);
$_SESSION['user'] = $found['username'];
$_SESSION['display_name'] = $found['display_name'] ?? $found['username'];
$_SESSION['last_activity'] = time();

jsonResponse([
    'success' => true,
    'user' => [
        'username' => $found['username'],
        'display_name' => $found['display_name'] ?? $found['username']
    ]
]);
