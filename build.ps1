
# 构建输出目录
$BuildDir = "generated_modbus_code"

# 若 build 目录不存在则创建
if ((Test-Path $BuildDir)) {
    # 清空目录
    Remove-Item -Path .\$BuildDir -Recurse -Force
}