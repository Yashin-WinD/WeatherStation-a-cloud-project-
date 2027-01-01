import json
import os
import time
import boto3

sns = boto3.client("sns")
SNS_TOPIC_ARN = os.environ["SNS_TOPIC_ARN"]
TEMP_THRESHOLD = float(os.environ.get("TEMP_THRESHOLD", "38"))
HUMIDITY_THRESHOLD = float(os.environ.get("HUMIDITY_THRESHOLD", "85"))
COOLDOWN_SECONDS = int(os.environ.get("COOLDOWN_SECONDS", "300"))

# Lưu mốc thời gian gửi cảnh báo gần nhất theo từng device_id (giữ trong container Lambda)
LAST_ALERT_TIME = {}


def lambda_handler(event, context):
    print("Received telemetry:", json.dumps(event))

    device_id = event.get("device_id", "unknown")
    record_time = event.get("time", event.get("timestamp", 0))
    temp = float(event.get("temperature", 0))
    hum = float(event.get("humidity", 0))
    pressure = float(event.get("pressure", 0))

    alerts = []
    if temp > TEMP_THRESHOLD:
        alerts.append(f"Nhiệt độ cao: {temp}°C (ngưỡng > {TEMP_THRESHOLD}°C)")
    if hum > HUMIDITY_THRESHOLD:
        alerts.append(f"Độ ẩm cao: {hum}% (ngưỡng > {HUMIDITY_THRESHOLD}%)")

    if alerts:
        now = time.time()
        last_sent = LAST_ALERT_TIME.get(device_id, 0)
        elapsed = now - last_sent

        if elapsed < COOLDOWN_SECONDS:
            remaining = int(COOLDOWN_SECONDS - elapsed)
            print(f"Cooldown active for {device_id}. Skipping SNS ({remaining}s remaining).")
            return {
                "status": "COOLDOWN_SKIPPED",
                "device_id": device_id,
                "remaining_seconds": remaining,
                "alerts": alerts,
            }

        sns.publish(
            TopicArn=SNS_TOPIC_ARN,
            Subject=f"[CẢNH BÁO THỜI TIẾT] Trạm {device_id}",
            Message=(
                f"Trạm: {device_id}\n"
                f"Thời gian (Unix): {record_time}\n"
                f"Nhiệt độ: {temp}°C | Độ ẩm: {hum}% | Áp suất: {pressure} hPa\n\n"
                f"Cảnh báo:\n- " + "\n- ".join(alerts)
            ),
        )
        LAST_ALERT_TIME[device_id] = now
        print("SNS alert published:", alerts)
        return {"status": "ALERT_SENT", "device_id": device_id, "alerts": alerts}

    print("Telemetry normal.")
    return {"status": "OK", "device_id": device_id}
