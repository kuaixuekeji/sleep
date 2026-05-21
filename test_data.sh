#!/bin/bash
# Generate test sleep data for the past 14 days
HOST="http://localhost:8080"
KEY="change-me-to-a-random-secret-key"

for i in $(seq 14 -1 0); do
    DATE=$(date -v-${i}d +%Y-%m-%d 2>/dev/null || date -d "-${i} days" +%Y-%m-%d)
    # Randomize data slightly per day
    TOTAL=$((420 + RANDOM % 120))  # 7-9 hours in minutes
    DEEP=$((TOTAL * 20 / 100 + RANDOM % 40))
    LIGHT=$((TOTAL * 65 / 100 + RANDOM % 30))
    AWAKE=$((TOTAL - DEEP - LIGHT))
    SCORE=$((65 + RANDOM % 36))  # 65-100
    MOVES=$((RANDOM % 20))
    SLEEP_H=$((23 - RANDOM % 2))
    SLEEP_M=$((RANDOM % 60))
    WAKE_H=$((6 + RANDOM % 2))
    WAKE_M=$((RANDOM % 60))

    printf -v SLEEP_T "%02d:%02d" $SLEEP_H $SLEEP_M
    printf -v WAKE_T "%02d:%02d" $WAKE_H $WAKE_M

    curl -s -X POST "$HOST/backend/api.php?action=upload" \
        -H "Authorization: Bearer $KEY" \
        -H "Content-Type: application/json" \
        -d "{
            \"username\":\"admin\",
            \"date\":\"$DATE\",
            \"sleep_time\":\"$SLEEP_T\",
            \"wake_time\":\"$WAKE_T\",
            \"total_duration_minutes\":$TOTAL,
            \"deep_duration_minutes\":$DEEP,
            \"light_duration_minutes\":$LIGHT,
            \"awake_duration_minutes\":$AWAKE,
            \"movement_count\":$MOVES,
            \"score\":$SCORE,
            \"white_noise_used\":true,
            \"white_noise_type\":\"rain\",
            \"device_id\":\"m5stick-s3-001\",
            \"firmware_version\":\"1.0.0\"
        }" > /dev/null
    echo "Uploaded $DATE (score: $SCORE)"
done
echo "Done! 15 days of test data created."
