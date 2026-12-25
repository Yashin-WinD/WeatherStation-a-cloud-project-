import json
import os
from decimal import Decimal
import boto3
from boto3.dynamodb.conditions import Key

dynamodb = boto3.resource("dynamodb")
table = dynamodb.Table(os.environ.get("TABLE_NAME", "WeatherStation"))


class DecimalEncoder(json.JSONEncoder):
    def default(self, obj):
        if isinstance(obj, Decimal):
            return int(obj) if obj % 1 == 0 else float(obj)
        return super().default(obj)


def lambda_handler(event, context):
    params = event.get("queryStringParameters") or {}
    device_id = params.get("device_id", "weather-station-01")

    try:
        limit = max(1, min(int(params.get("limit", 20)), 100))
    except ValueError:
        limit = 20

    resp = table.query(
        KeyConditionExpression=Key("device_id").eq(device_id),
        ScanIndexForward=False,
        Limit=limit,
    )
    items = resp.get("Items", [])
    items.reverse()

    # CORS is enforced centrally by API Gateway HTTP API (WeatherStationAPI)
    return {
        "statusCode": 200,
        "headers": {
            "Content-Type": "application/json",
        },
        "body": json.dumps(items, cls=DecimalEncoder),
    }
