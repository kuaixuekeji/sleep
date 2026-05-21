<?php
require_once __DIR__ . '/config/config.php';
require_once __DIR__ . '/helpers/response.php';
require_once __DIR__ . '/helpers/auth.php';
require_once __DIR__ . '/helpers/storage.php';

$action = $_GET['action'] ?? '';

// Upload: device posts sleep data with secret key
if ($action === 'upload') {
    if ($_SERVER['REQUEST_METHOD'] !== 'POST') {
        errorResponse('Method not allowed', 405);
    }
    validateUploadKey();

    $body = json_decode(file_get_contents('php://input'), true);
    if (!$body) {
        errorResponse('无效的请求数据');
    }

    $required = ['username', 'date', 'sleep_time', 'wake_time', 'score'];
    foreach ($required as $field) {
        if (empty($body[$field])) {
            errorResponse("缺少必填字段: {$field}");
        }
    }

    if (!preg_match('/^\d{4}-\d{2}-\d{2}$/', $body['date'])) {
        errorResponse('日期格式错误，需为 YYYY-MM-DD');
    }

    $record = [
        'username'           => $body['username'],
        'date'               => $body['date'],
        'sleep_time'         => $body['sleep_time'],
        'wake_time'          => $body['wake_time'],
        'total_duration_minutes' => intval($body['total_duration_minutes'] ?? 0),
        'deep_duration_minutes'   => intval($body['deep_duration_minutes'] ?? 0),
        'light_duration_minutes'  => intval($body['light_duration_minutes'] ?? 0),
        'awake_duration_minutes'  => intval($body['awake_duration_minutes'] ?? 0),
        'movement_count'     => intval($body['movement_count'] ?? 0),
        'score'              => intval($body['score']),
        'score_tier'         => scoreToTier(intval($body['score'])),
        'white_noise_used'   => boolval($body['white_noise_used'] ?? false),
        'white_noise_type'   => $body['white_noise_type'] ?? '',
        'device_id'          => $body['device_id'] ?? '',
        'firmware_version'   => $body['firmware_version'] ?? '',
        'recorded_at'        => $body['recorded_at'] ?? date('c'),
        'saved_at'           => date('c'),
    ];

    writeUserData($body['username'], $body['date'], $record);
    jsonResponse(['success' => true, 'message' => '数据已保存']);
}

// Today: get today's sleep data for logged-in user
if ($action === 'today') {
    requireSession();
    $username = $_SESSION['user'];
    $date = date('Y-m-d');
    $data = readUserData($username, $date);
    jsonResponse(['success' => true, 'date' => $date, 'data' => $data]);
}

// 7days: get last 7 days sleep data for logged-in user
if ($action === '7days') {
    requireSession();
    $username = $_SESSION['user'];
    $results = [];
    for ($i = 6; $i >= 0; $i--) {
        $date = date('Y-m-d', strtotime("-{$i} days"));
        $data = readUserData($username, $date);
        if ($data) {
            $results[] = $data;
        }
    }
    jsonResponse(['success' => true, 'data' => $results]);
}

// Month: get all data for a month (for calendar view)
if ($action === 'month') {
    requireSession();
    $username = $_SESSION['user'];
    $year = intval($_GET['year'] ?? date('Y'));
    $month = intval($_GET['month'] ?? date('m'));
    $dates = listUserDates($username, $year, $month);
    $results = [];
    foreach ($dates as $d) {
        $data = readUserData($username, $d);
        if ($data) {
            $results[] = $data;
        }
    }
    jsonResponse(['success' => true, 'year' => $year, 'month' => $month, 'data' => $results]);
}

errorResponse('未知的 action 参数，可用值: upload, today, 7days, month');

function scoreToTier($score) {
    if ($score >= 85) return 'excellent';
    if ($score >= 70) return 'good';
    if ($score >= 60) return 'average';
    return 'poor';
}
