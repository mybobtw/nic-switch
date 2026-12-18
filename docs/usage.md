# 使用說明

## 1. 取得與建置
```powershell
.\build.bat
```
- 需 Visual Studio（MSVC，x64）。`build.bat` 內寫死路徑 `C:\Program Files\Microsoft Visual Studio\18\Community`，版本不同請修改。
- 產出 `build\nic-switch_x64.exe`（單一執行檔，GUI 與 CLI 共用）。
- 版本號為建置時間 `YYYYMMDD_HHMMSS`：右鍵 exe → 內容 → 詳細資料 →「檔案版本」可見。

## 2. 啟動
- 雙擊 `nic-switch_x64.exe`（會跳 UAC，需系統管理員權限）。
- 啟動時自動檢查環境（`netsh.exe`、`iphlpapi.dll`、管理員權限）；缺少時跳出視窗並附修復指令。
- `nic-switch_x64.exe --tray`：啟動後直接隱藏到系統匣。

## 3. 視窗操作

### 3.1 網卡管理
1. 清單顯示所有網卡（與 Windows「網路連線」一致），狀態：已連線（綠）、未連線（橘）、已停用（紅）。
2. 無線網卡已連線時，「訊號」欄顯示三格三角形與優／良／劣（見 `spec.md` 門檻）。
3. 點欄位標題排序，再點一次反向。
4. 點選網卡，下方「網卡參數」顯示 IP、遮罩、閘道、DNS、MAC、DHCP 等。
5. **套用方案**：先選網卡，再用「套用方案」旁的下拉選方案，按「套用方案」按鈕。
6. **啟用網卡／停用網卡**：選取網卡後按對應按鈕。
7. 插拔網卡會在 3 秒內自動更新清單；也可按「重新整理」。
8. **連接 Wi-Fi**：雙擊「無線」網卡，開啟「連接無線網路」視窗：
   1. 清單顯示附近的網路（SSID、訊號優／良／劣、安全性、已連線／已儲存）。
   2. 選一個網路，按「連線」或直接雙擊。已儲存的網路不需密碼。
   3. 第一次連線的 WPA2-個人網路，先在「密碼」欄輸入密碼再連線；開放網路不需密碼。
   4. 「中斷連線」斷開目前連線；「重新掃描」更新清單。
   5. 企業（802.1X）、新的 WPA3、隱藏網路請先用 Windows 連線一次。

### 3.2 網路方案
1. 用「選擇方案」下拉選要編輯的方案（預設 5 組）。
2. 填方案名稱；勾「使用 DHCP」或填 IP、遮罩、閘道、DNS。
3. 按「儲存方案」。
4. 「新增方案」增加一組（最多 20 組）；「刪除方案」刪除目前選的（至少保留 1 組，會先確認）。

### 3.3 排程
1. 設定動作（套用方案／啟用網卡／停用網卡）、網卡、方案（僅「套用方案」需要）、週期（每日／每週＋星期）、時間（時、分）。
2. 勾「啟用此排程」，按「**確定新增**」。成功會跳出視窗並顯示下次執行時間。
3. 修改既有排程：在列表點選 → 改欄位 → 按「**確定修改**」。
4. 刪除：點選後按「刪除」。
5. 列表最右欄「下次執行」由 Windows 工作排程器提供；顯示「未建立」代表寫入失敗。
6. 在 Windows 查看：開啟工作排程器（`taskschd.msc`）→ 工作排程器程式庫 → `NicSwitch` 資料夾；工作名稱 `Sched_編號`，「描述」欄有動作內容。
7. 完全相同的排程不能重複新增。

### 3.4 選項
- 勾選「隨 Windows 開機自動啟動」：開機後隱藏到系統匣。
- 顯示版本與 logo。

### 3.5 系統匣
- 最小化：隱藏到系統匣。
- 按關閉（X）：只要有排程啟用就縮到系統匣，否則結束。
- 雙擊匣圖示還原；右鍵 →「顯示」或「結束」（真正結束）。

## 4. 命令列
需在系統管理員終端機使用（變更網卡與排程需要）。支援輸出轉向（`>`、`>>`、管線）。

注意：`nic-switch_x64.exe` 是視窗（GUI）程式，終端機不會等它跑完，也拿不到結束代碼；要等待可用 `Start-Process .\nic-switch_x64.exe -Wait -NoNewWindow -ArgumentList "list"`。互動時程式輸出結束後會自動補送一次 Enter，讓提示字元重繪。

```powershell
.\nic-switch_x64.exe list --json
.\nic-switch_x64.exe show --nic "乙太網路"
.\nic-switch_x64.exe apply --nic "乙太網路" --profile 2
.\nic-switch_x64.exe profile-set --profile 1 --ip 192.168.1.50 --mask 255.255.255.0 --gw 192.168.1.1 --dns1 8.8.8.8
.\nic-switch_x64.exe schedule-add --action disable --nic "乙太網路 2" --mode weekly --day fri --time 22:30
.\nic-switch_x64.exe wifi-list --nic Wi-Fi
.\nic-switch_x64.exe wifi-connect --nic Wi-Fi --ssid MyWifi
.\nic-switch_x64.exe /? >> readme.txt          # 把說明寫入檔案
```
完整指令表見 `features.md`。結束代碼：0 成功、1 執行失敗、2 參數錯誤。

## 5. 檔案位置
| 檔案 | 位置 | 說明 |
|---|---|---|
| 設定檔 | exe 同資料夾 `nic-switch_x64.xml` | 方案與排程；刪除即回到預設 5 組方案 |
| 記錄檔 | exe 同資料夾 `nic-switch_x64.log` | 排程執行結果 |
| 排程工作 | 工作排程器 `\NicSwitch\Sched_N` | 程式建立／刪除 |
| 開機啟動 | `HKCU\Software\Microsoft\Windows\CurrentVersion\Run\NicSwitch` | 選項頁勾選時寫入 |

## 6. 移除
1. 在排程頁刪除所有排程（或 `schtasks /Delete /TN "\NicSwitch\Sched_N" /F`，需管理員）。
2. 選項頁取消「隨 Windows 開機自動啟動」。
3. 刪除程式資料夾。

## 7. 疑難排解
| 現象 | 處理 |
|---|---|
| 啟用／停用／套用無效 | 確認以系統管理員身分執行 |
| 排程列表「下次執行」顯示「未建立」 | 以系統管理員執行後重新「確定修改」 |
| 排程沒有在時間點執行 | 工作僅在使用者登入時執行；錯過的會在開機或喚醒後補跑；查看 `nic-switch_x64.log` |
| 無線訊號欄空白 | 只有無線網卡且已連線才顯示 |
| 雙擊網卡沒有反應 | 只有「無線」網卡可雙擊；已停用的先按「啟用網卡」 |
| Wi-Fi 連線逾時 | 密碼可能錯誤（新建的設定會自動移除），或訊號太弱；已儲存的網路請確認 Windows 內的密碼正確 |
| 終端機輸出夾雜提示字元 | 視窗程式的特性；用 `Start-Process ... -Wait -NoNewWindow` 執行，或把輸出轉向到檔案 |

## 8. 發佈與更新
- 執行檔只在 GitHub 儲存庫的 Releases 頁發佈（`nic-switch_x64.exe` 單一檔案），儲存庫中不含執行檔。
- 更新時：關閉執行中的程式（系統匣右鍵 →「結束」）→ 用新檔覆蓋舊檔；設定檔 `nic-switch_x64.xml` 在同資料夾，會被保留。
- 舊版（檔名 `nic-switch`）的設定檔 `nic-switch.xml` 需改名為 `nic-switch_x64.xml` 才會被讀取。
- 想確認版本：右鍵 exe → 內容 → 詳細資料 →「檔案版本」，或執行 `nic-switch_x64.exe version`。
