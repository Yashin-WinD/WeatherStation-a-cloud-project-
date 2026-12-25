import json
import os
import boto3

sns = boto3.client("sns")
SNS_TOPIC_ARN = os.environ["SNS_TOPIC_ARN"]
TEMP_THRESHOLD = float(os.environ.get("TEMP_THRESHOLD", "38"))
HUMIDITY_THRESHOLD = float(os.environ.get("HUMIDITY_THRESHOLD", "85"))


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
        print("SNS alert published:", alerts)
        return {"status": "ALERT_SENT", "alerts": alerts}

    print("Telemetry normal.")
    return {"status": "OK"}
