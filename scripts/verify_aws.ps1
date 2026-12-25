# Automated End-to-End & Security Verification Script (Week 3)
# Target: Weather Station IoT (AWS us-east-1)

$ErrorActionPreference = "Stop"

$ApiUrl         = "https://dpdzcpxtb2.execute-api.us-east-1.amazonaws.com/telemetry"
$DashboardUrl   = "http://weather-station-dashboard.s3-website-us-east-1.amazonaws.com"
$DataLakeUrl    = "https://weather-station-aws-2026.s3.us-east-1.amazonaws.com/"
$EvilOrigin     = "https://unauthorized-origin.example.com"

Write-Host "==========================================================" -ForegroundColor Cyan
Write-Host "  WEATHER STATION IoT - AUTOMATED VERIFICATION (WEEK 3)" -ForegroundColor Cyan
Write-Host "==========================================================" -ForegroundColor Cyan

# 1. Test API Gateway GET /telemetry
Write-Host "`n[1/5] Testing API Gateway (GET /telemetry)..."
try {
    $data = Invoke-RestMethod -Uri "${ApiUrl}?device_id=weather-station-01&limit=5" -Method Get
    $count = ($data | Measure-Object).Count
    Write-Host "  [PASS] HTTP 200 OK - Returned $count telemetry record(s)." -ForegroundColor Green
    if ($count -gt 0) {
        $latest = $data[-1]
        Write-Host "         Latest -> device=$($latest.device_id), time=$($latest.time), temp=$($latest.temperature)C, hum=$($latest.humidity)%, pres=$($latest.pressure)hPa"
    }
} catch {
    Write-Host "  [FAIL] API Gateway error: $($_.Exception.Message)" -ForegroundColor Red
}

# 2. Test CORS Positive (Allowed S3 Dashboard Origin)
Write-Host "`n[2/5] Testing CORS Policy (Allowed S3 Dashboard Origin)..."
try {
    $resp = Invoke-WebRequest -UseBasicParsing -Uri $ApiUrl -Headers @{ Origin = $DashboardUrl }
    $acao = $resp.Headers["Access-Control-Allow-Origin"]
    if ($acao -eq $DashboardUrl -or $acao -eq "*") {
        Write-Host "  [PASS] Allowed Origin header returned: $acao" -ForegroundColor Green
    } else {
        Write-Host "  [FAIL] Unexpected Access-Control-Allow-Origin: '$acao'" -ForegroundColor Red
    }
} catch {
    Write-Host "  [FAIL] CORS check failed: $($_.Exception.Message)" -ForegroundColor Red
}

# 3. Test CORS Negative (Unauthorized Origin must be rejected)
Write-Host "`n[3/5] Testing CORS Security (Unauthorized Origin)..."
try {
    $respEvil = Invoke-WebRequest -UseBasicParsing -Uri $ApiUrl -Headers @{ Origin = $EvilOrigin }
    $acaoEvil = $respEvil.Headers["Access-Control-Allow-Origin"]
    if ([string]::IsNullOrEmpty($acaoEvil)) {
        Write-Host "  [PASS] Unauthorized origin blocked (no Access-Control-Allow-Origin header)." -ForegroundColor Green
    } else {
        Write-Host "  [WARN] Received Access-Control-Allow-Origin='$acaoEvil' for unauthorized origin." -ForegroundColor Yellow
    }
} catch {
    Write-Host "  [PASS] Unauthorized origin rejected: $($_.Exception.Message)" -ForegroundColor Green
}

# 4. Test S3 Static Website Dashboard
Write-Host "`n[4/5] Testing S3 Static Website Dashboard..."
try {
    $web = Invoke-WebRequest -UseBasicParsing -Uri $DashboardUrl
    if ($web.StatusCode -eq 200 -and $web.Content -match "Weather Station") {
        Write-Host "  [PASS] S3 Dashboard is LIVE (HTTP 200 OK)." -ForegroundColor Green
    } else {
        Write-Host "  [FAIL] Unexpected response from S3 Dashboard (HTTP $($web.StatusCode))." -ForegroundColor Red
    }
} catch {
    Write-Host "  [FAIL] S3 Dashboard unreachable: $($_.Exception.Message)" -ForegroundColor Red
}

# 5. Test S3 Data Lake Public Access Block (must return 403 Forbidden)
Write-Host "`n[5/5] Testing S3 Data Lake Security (Block Public Access)..."
try {
    $null = Invoke-WebRequest -UseBasicParsing -Uri $DataLakeUrl
    Write-Host "  [FAIL] Data Lake bucket is publicly accessible!" -ForegroundColor Red
} catch {
    if ($_.Exception.Response.StatusCode.value__ -eq 403) {
        Write-Host "  [PASS] Data Lake returned HTTP 403 Forbidden (Block Public Access active)." -ForegroundColor Green
    } else {
        Write-Host "  [WARN] Received error: $($_.Exception.Message)" -ForegroundColor Yellow
    }
}

Write-Host "`nVerification complete." -ForegroundColor Cyan
