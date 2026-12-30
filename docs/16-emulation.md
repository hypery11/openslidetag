# 16 韌體模擬（Unicorn）進度與邊界（2026-12-28）

工具：[tools/emulate_boot.py](../tools/emulate_boot.py)（Unicorn 2.1.4，Cortex-M Thumb）。

## 為什麼不能直接開 VM/QEMU

OM6626 是 OnMicro 私有 SoC，QEMU/Renode/VM 都沒有它的機器模型。
韌體是裸機程式，開機就摸 PLL、QSPI Flash、NVIC、BLE 控制器等專屬暫存器；
用通用 Cortex-M 板跑會在第一個輪詢就卡死。正確做法是函數級模擬（Unicorn）
加週邊行為樁，不是開虛擬機裝系統。

## 已跑到的地方

| 里程碑 | 結果 |
|---|---|
| 向量表載入、Reset 執行 | OK（SP 0x200124E0 / Reset 0x004040E1）|
| 第一個卡點 | `FUN_0040888C` 輪詢 0xE004200C 狀態位；補該區讀回 FF 後通過 |
| C 執行期初始化 | 通過 init 陣列（`0x404EFE` 逐項呼叫）、memcpy/memset（0x4548AC/C0）正常 |
| 低位址視窗 | memcpy 目的地 0x00200000（晶片 XIP/ROM 視窗），補映射後通過 |
| 目前終點 | init 後跳至 0x503000（Flash 映射尾端）停住：某函數指標來自尚未建模的週邊/中斷狀態 |

## 邊界（為什麼全系統模擬不實際）

- BLE 協議棧靠定時器中斷與射頻事件推進；Unicorn 不產生這些中斷，
  全開機模擬需要逐個週邊寫行為模型（時鐘、QSPI、BLE 控制器、RTC、I2C FM11），
  工作量以週計，且射頻行為本質上模擬不出來（還是要實機）。
- 性價比最高的路線是**函數級模擬**：把 AT 解析器、XTE 處理器、配置邏輯
  單獨載入 Unicorn/Ghidra 模擬器餵輸入，直接挖指令表與分支，不必等全開機。

## 下一步（排程）

1. 以 Unicorn 呼叫 FA01 AT 寫入處理函數，餵 `AT+` 前綴字串窮舉指令表。
2. 對 XTE 收包分派函數餵偽造封包，驗證 opcode 表（與 04 章對照）。
3. 需要全開機時，再逐個補週邊樁（先 NVIC/SysTick，讓排程器先動）。
