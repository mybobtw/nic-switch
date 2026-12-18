# nic-switch

Windows 網卡管理小工具：查看與管理有線／無線網卡，一鍵套用事先設定的 IPv4 方案，並可排程自動切換。

> Win32 GUI + 命令列（CLI）｜MSVC x64｜需系統管理員權限

## 功能

- **網卡管理**：清單與 Windows「網路連線」一致；狀態以顏色區分（已連線／未連線／已停用）；無線網卡顯示訊號強度（優／良／劣）；可啟用、停用；插拔網卡自動更新。
- **網路方案**：可自訂組數（預設 5 組，最多 20 組），每組可設 DHCP 或固定 IP、遮罩、閘道、DNS，並套用到任一網卡。
- **排程**：每日或每週定時，執行「套用方案／啟用網卡／停用網卡」；由 Windows 工作排程器執行，可建立多筆。
- **系統匣與開機啟動**：最小化縮到系統匣；可隨 Windows 開機自動啟動並隱藏。
- **命令列**：所有功能皆可用 CLI 操作，支援 `--json` 輸出與輸出轉向。

## 下載

到 [Releases](../../releases) 下載，兩個檔案放在同一資料夾：

| 檔案 | 用途 |
|---|---|
| `nic-switch.exe` | GUI 版（視窗） |
| `nic-switch.com` | CLI 主控台版（逐頁說明、可取得結束代碼） |

## 快速使用

**視窗**：以系統管理員身分執行 `nic-switch.exe`。

**命令列**（系統管理員終端機）：

```powershell
nic-switch /?                                           # 說明（逐頁顯示）
nic-switch list                                         # 列出網卡
nic-switch apply --nic "乙太網路" --profile 2           # 套用方案
nic-switch schedule-add --action disable --nic "乙太網路 2" --mode weekly --day fri --time 22:30
nic-switch /? >> readme.txt                             # 說明寫入檔案
```

## 從原始碼建置

需要 Visual Studio（MSVC，x64）：

```powershell
.\build.bat
```

產出 `build\nic-switch.exe` 與 `build\nic-switch.com`；檔案版本為建置時間 `YYYYMMDD_HHMMSS`。

## 文件

| 文件 | 內容 |
|---|---|
| [使用說明](docs/usage.md) | 安裝、各頁籤操作、CLI 範例、疑難排解 |
| [功能說明](docs/features.md) | 完整功能與 CLI 指令表、設定檔格式 |
| [規格](docs/spec.md) | 資料來源、系統呼叫、排程規格、規範對照 |
| [差異說明](docs/differences.md) | 與原始需求的差異、GUI／CLI 對照、版本演進 |
