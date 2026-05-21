<?php

function requireSession() {
    if (session_status() === PHP_SESSION_NONE) {
        session_start();
    }
    if (empty($_SESSION['user'])) {
        errorResponse('未登录，请先登录', 401);
    }
    if (isset($_SESSION['last_activity']) && (time() - $_SESSION['last_activity'] > SESSION_TIMEOUT)) {
        session_destroy();
        errorResponse('会话已过期，请重新登录', 401);
    }
    $_SESSION['last_activity'] = time();
}

function validateUploadKey() {
    $headers = getallheaders();
    $authHeader = $headers['Authorization'] ?? '';
    $providedKey = '';
    if (preg_match('/^Bearer\s+(.+)$/', $authHeader, $matches)) {
        $providedKey = $matches[1];
    }
    if (!hash_equals(UPLOAD_SECRET_KEY, $providedKey)) {
        errorResponse('未授权的上传请求', 403);
    }
}
