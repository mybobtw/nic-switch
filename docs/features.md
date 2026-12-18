# nic-switch 功能說明

Windows 網卡管理小工具。Win32 GUI + 命令列，MSVC x64 編譯。變更網卡設定需系統管理員權限（exe 內嵌 `requireAdministrator`）。

## 1. 專案概覽

| 項目 | 內容 |
|---|---|
| 語言／編譯 | C++（Win32 API），MSVC x64，`build.bat` 建置 |
| 輸出 | `build\nic-switch.exe`（GUI 版）與 `build\nic-switch.com`（主控台版，給 CLI 使用）；檔名固定 |
| 版本號 | 內嵌於 exe 的「檔案版本」「產品版本」，格式 `YYYYMMDD_HHMMSS`（建置時間）；視窗標題與「選項」頁也顯示 |
| 設定檔 | exe 同資料夾 `nic-switch.xml`（UTF-8） |
| 記錄檔 | exe 同資料夾 `nic-switch.log`（排程執行結果） |
| 圖示 | `network-tree.svg` → `res\app.ico`（`tools\make-ico.ps1` 產生），用於 exe、視窗、系統匣、選項頁 logo |
| 實作方式 | 網卡清單：WMI `Win32_NetworkAdapter` + `GetAdaptersAddresses` + WLAN API；變更設定：`netsh`；排程：Windows 工作排程器（`schtasks`） |

## 2. 圖形介面（GUI）

視窗共五個頁籤，各頁籤、按鈕、標籤色彩不同；全域字型 14px（Microsoft JhengHei UI）。

### 2.1 網卡管理
- 網卡清單與 Windows「網路連線」資料夾一致（含已停用的、VPN、虛擬網卡）。
- 欄位：名稱、類型（有線／無線）、狀態、訊號、IPv4、說明。
- **狀態**（顏色區分）：
  - 已連線（綠）
  - 未連線（橘）：已啟用但沒連上網路（含網路線拔除）
  - 已停用（紅）
- **訊號**（僅無線網卡且已連線）：三格三角形圖示 + 文字 + 百分比
  - 優（綠，3 格）：訊號品質 ≥ 70%
  - 良（橘，2 格）：40%–69%
  - 劣（紅，1 格）：< 40%
  - 百分比為 Windows `wlanSignalQuality`（0–100）；門檻為本專案自訂。
- 點欄位標題排序，再點一次切換遞增／遞減（IPv4 依數值、訊號依百分比排序）。
- **網卡參數**表格：選取網卡後顯示說明、MAC、DHCP（含伺服器）、IPv4 位址、子網路遮罩、預設閘道、DNS 伺服器、DNS 尾碼、連線速度、MTU、介面索引；無線網卡另顯示 SSID 與訊號強度。
- 操作按鈕：
  - 套用方案：把下拉選到的方案套用到選取網卡。
  - 啟用網卡／停用網卡。
  - 重新整理。
- **動態偵測**：每 3 秒偵測，網卡插拔、狀態或 IP 變化自動更新，並保留選取項目。

### 2.2 網路方案
- 方案數可自訂：預設 5 組，可新增／刪除，上限 20 組、至少 1 組（刪除前確認）。
- 每組：名稱、DHCP（自動取得）或固定 IP（IP、遮罩、閘道、慣用 DNS、其他 DNS）。
- 儲存時檢查 IPv4 格式。
- 刪除方案時，排程中參照的方案編號自動調整。

### 2.3 排程
- 交由 **Windows 工作排程器**執行，可建立多筆，程式不需常駐。
- 動作：套用方案、啟用網卡、停用網卡。
- 週期：每日，或每週的指定星期；指定時間（時:分）。
- 按鈕：確定新增、確定修改、刪除；成功或失敗會跳出結果視窗。
- 列表含「下次執行（Windows 工作排程器）」欄；顯示「未建立」代表寫入失敗。
- 完全相同（動作、網卡、方案、週期、時間）的排程會被拒絕。
- Windows 端工作：
  - 位置 `\NicSwitch\Sched_<編號>`，「說明」欄含動作、網卡、方案、週期、時間。
  - 以使用者登入時執行、最高權限；錯過排程（睡眠或關機）於開機或喚醒後補跑；執行上限 5 分鐘。
  - 實際執行 `nic-switch.exe --run-schedule <編號>`（無視窗），結果記於 `nic-switch.log`。

### 2.4 選項
- 隨 Windows 開機自動啟動（HKCU Run，`--tray` 啟動後隱藏至系統匣）。
- 顯示版本與 logo。

### 2.5 說明
- 程式內說明表格：狀態顏色、訊號判斷、排序、自動更新、排程、設定檔位置。

## 3. 系統匣與啟動行為
- 啟動時一律建立系統匣圖示：雙擊還原；右鍵選單「顯示」「結束」。
- 最小化 → 隱藏到系統匣（不留工作列）。
- 關閉視窗（X）：只要有任一筆排程啟用，縮到系統匣不結束；否則結束程式。
- `--tray` 啟動：不顯示視窗，直接待命於系統匣。
- 啟動時環境檢查：缺 `netsh.exe`、`iphlpapi.dll` 或未以系統管理員執行時，跳出視窗並附修復指令。

## 4. 命令列（CLI）

所有功能皆可由命令列操作。需在**系統管理員**終端機執行。無參數則開啟視窗。結束代碼：0 成功、1 執行失敗、2 參數錯誤。
建置會產生兩個檔案，放在同一資料夾：
- `nic-switch.exe`：GUI 版（視窗、系統匣、工作排程器、開機啟動都用它）。
- `nic-switch.com`：主控台版，內容與 exe 相同、只負責 CLI。在終端機輸入 `nic-switch`（不加副檔名）時，Windows 依 PATHEXT 會優先執行 `.com`，所以 cmd／PowerShell 會等它結束、可取得結束代碼，且 `nic-switch /?` 與 `--help` 會**逐頁顯示**（空白鍵或 Enter 下一頁，Q 或 Esc 結束；導向到檔案或管線時一次輸出全部）。
- `nic-switch.com` 不加參數或加 `--tray` 時，會轉而開啟 GUI 版 exe。
- 若直接執行 `nic-switch.exe <指令>`，也能用，且支援轉向，例如 `nic-switch.exe /? >> readme.txt`（UTF-8 文字，`>` 覆寫、`>>` 附加，也可用管線）。但 cmd 不會等它結束，檔案會在程式跑完後才完整；互動模式下輸出結束會自動補送一次 Enter 讓提示字元重繪，且不分頁。

### 網卡
| 指令 | 說明 |
|---|---|
| `list [--json]` | 列出網卡（名稱、類型、狀態、訊號、IPv4、說明） |
| `show --nic <名稱>` | 顯示網卡網路參數 |
| `enable --nic <名稱>` | 啟用網卡 |
| `disable --nic <名稱>` | 停用網卡 |
| `apply --nic <名稱> --profile <編號\|名稱>` | 套用方案 |

### 網路方案
| 指令 | 說明 |
|---|---|
| `profiles [--json]` | 列出方案 |
| `profile-add [--name X] [--dhcp \| --ip A --mask M [--gw G] [--dns1 D] [--dns2 D]]` | 新增方案 |
| `profile-set --profile P [--name X] [--dhcp\|--static] [--ip ..] [--mask ..] [--gw ..] [--dns1 ..] [--dns2 ..]` | 修改方案（給了 IP 類參數即視為固定 IP） |
| `profile-delete --profile P` | 刪除方案 |

### 排程（寫入 Windows 工作排程器）
| 指令 | 說明 |
|---|---|
| `schedules [--json]` | 列出排程與下次執行時間 |
| `schedule-add --action apply\|enable\|disable --nic N [--profile P] --mode daily\|weekly [--day 0-6\|sun..sat] --time HH:MM [--disabled]` | 新增（apply 需 `--profile`，weekly 需 `--day`） |
| `schedule-set --id N [--action ..] [--nic ..] [--profile ..] [--mode ..] [--day ..] [--time ..] [--enabled\|--disabled]` | 修改 |
| `schedule-delete --id N` | 刪除（同步刪除 Windows 工作） |
| `schedule-run --id N` | 立即執行（等同 `--run-schedule N`） |

### 其他
| 指令 | 說明 |
|---|---|
| `autostart [on\|off]` | 查詢／設定隨 Windows 開機自動啟動 |
| `version` | 顯示版本 |
| `--tray` | 啟動視窗並隱藏到系統匣 |
| `--help` | 說明 |

範例：
```powershell
.\nic-switch.exe list --json
.\nic-switch.exe apply --nic "乙太網路" --profile 2
.\nic-switch.exe schedule-add --action disable --nic "乙太網路 2" --mode weekly --day fri --time 22:30
```

## 5. 設定檔格式（`nic-switch.xml`）
```xml
<Config>
  <Profiles>
    <Profile id="1" name="方案1" dhcp="1" ip="" mask="255.255.255.0" gateway="" dns1="" dns2=""/>
  </Profiles>
  <Schedules nextId="2">
    <Schedule id="1" enabled="1" action="2" nic="乙太網路" profile="0" mode="0" day="1" hour="8" minute="0"/>
  </Schedules>
</Config>
```
- `action`：0 套用方案、1 啟用網卡、2 停用網卡；`mode`：0 每日、1 每週；`day`：0 = 週日 … 6 = 週六；`profile`：方案索引（從 0 起）。
- 設定檔被排除於版本控制（`.gitignore`）。

## 6. 專案結構
```
nic-switch/
├─ src/main.cpp          主程式（GUI、CLI、排程、網卡列舉）
├─ res/app.rc, app.ico   版本資源與圖示
├─ tools/make-ico.ps1    由 SVG 圖形產生 app.ico
├─ network-tree.svg      logo 來源
├─ build.bat             建置（產生版本號、rc、cl；輸出 exe 與 com）
├─ docs/                 文件（features.md、usage.md）
└─ README.md
```

## 7. 建置
```powershell
.\build.bat
```
需要 Visual Studio（MSVC）；`build.bat` 內寫死 VS 路徑 `C:\Program Files\Microsoft Visual Studio\18\Community`，其他版本需修改。

## 8. 已知限制
- 網卡「已停用」以 `ConfigManagerErrorCode = 22` 判定；「未連線」涵蓋所有已啟用但未連上的情況。
- 無線判斷：屬於 Windows WLAN 介面，或 WMI 類型／描述含 Wireless、Wi-Fi、802.11。
- 排程工作設為「使用者登入時才執行」，未登入 Windows 時不會執行。
- 舊版（單一排程）的設定不會自動移轉。
- 網卡名稱含雙引號（`"`）時，套用方案不支援。
- `nic-switch.com` 不要求系統管理員（asInvoker），但變更網卡、寫入工作排程器需要；非管理員終端機會得到「操作失敗」訊息。`nic-switch.exe` 需要系統管理員。
- 本專案尚未在有 Wi-Fi 網卡的機器上測試訊號顯示；排程與 CLI 的實際執行亦待使用者驗證。
