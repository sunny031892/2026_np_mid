# Network Programming Midterm

## 1. 怎麼編譯
這份作業是在 Linux 環境下測試的，直接用 `gcc` 編譯：

```bash
gcc chat_server.c -o chat_server
gcc chat_client.c -o chat_client

```
## 2. 怎麼執行
**先開 Server：**
直接執行就好，預設會監聽在 port 8023。
```bash
./chat_server

```
**再開 Client：**
開另一個終端機視窗，執行的指令格式是這樣：
```bash
./chat_client <Server_IP> <你的名字> [Port]

```
 * <Server_IP>: 伺服器 IP (在本機測試的話就打 127.0.0.1)
 * <你的名字>: 在聊天室想顯示的暱稱
 * [Port]: 沒打的話預設就是 8023
**測試範例：**
```bash
./chat_client 127.0.0.1 Sunny

```
## 3. 功能說明
**基礎要求：**
 * 實作了基本的 TCP Chat Server 跟 Client。
 * Server 端有使用 select() 來處理 I/O multiplexing，所以可以同時讓多個 Client 連線，而且只要有人傳訊息，就會廣播給線上所有人。
**額外加分功能 (Bonus)：**
為了讓聊天室比較好用，我多寫了幾個小功能：
 1. **上線提示**：有新的人連進來時，Server 會自動廣播系統訊息 (例如：>>> [System]: Sunny has joined the chat! <<<) 讓大家知道。
 2. **歷史訊息回放**：Server 會自動保留最新的 10 則訊息，這樣新加入的人一連線，就會先收到這 10 句話，比較容易跟上話題。
 3. **Log 紀錄**：Server 收到的所有對話跟系統通知，除了會印在終端機上，也會同步寫入到旁邊的 chat_log.txt 檔案做備份。
