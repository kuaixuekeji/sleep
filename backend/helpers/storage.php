<?php

function readUserData($username, $date) {
    $path = dataPath($username, $date);
    if (!file_exists($path)) {
        return null;
    }
    $content = file_get_contents($path);
    return json_decode($content, true);
}

function writeUserData($username, $date, $data) {
    $dir = DATA_DIR;
    if (!is_dir($dir)) {
        mkdir($dir, 0750, true);
    }
    $path = dataPath($username, $date);
    $json = json_encode($data, JSON_UNESCAPED_UNICODE | JSON_PRETTY_PRINT);
    file_put_contents($path, $json, LOCK_EX);
    chmod($path, 0640);
}

function listUserDates($username, $year, $month) {
    $pattern = DATA_DIR . sprintf('sleep_%s_%04d-%02d-*.json', $username, $year, $month);
    $files = glob($pattern);
    $dates = [];
    foreach ($files as $file) {
        $base = basename($file, '.json');
        $parts = explode('_', $base);
        $dates[] = end($parts);
    }
    sort($dates);
    return $dates;
}

function dataPath($username, $date) {
    return DATA_DIR . "sleep_{$username}_{$date}.json";
}
