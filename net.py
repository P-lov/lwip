import socket
import time

# ================= 配置区 =================
# 监听所有网卡。如果只监听特定网卡，可以改成你的电脑IP，例如 '192.168.1.5'
HOST = '192.168.1.5'  
PORT = 8080       # 必须与 STM32 代码中的 DEST_PORT 完全一致
# ==========================================

def start_tcp_server():
    # 创建 TCP/IP 套接字
    with socket.socket(socket.AF_INET, socket.SOCK_STREAM) as s:
        # 设置端口复用，防止程序重启时报 "Address already in use"
        s.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
        s.bind((HOST, PORT))
        s.listen(1) # 只允许 1 个客户端连接即可
        
        print(f"[*] 服务端已启动，正在监听端口 {PORT}...")
        print("[*] 等待 STM32 (TCP Client) 连接...\n")

        while True:
            # 阻塞等待客户端连接
            conn, addr = s.accept()
            with conn:
                print(f"[+] STM32 已连接! IP地址和端口: {addr}")
                
                total_bytes = 0
                start_time = time.time()
                last_print_time = start_time

                try:
                    while True:
                        # 尝试接收最多 4096 字节的数据 (对应你的 BATCH_SIZE * 4)
                        data = conn.recv(4096)
                        
                        if not data:
                            print("\n[-] STM32 断开连接 (收到空数据包)")
                            break

                        recv_length = len(data)
                        total_bytes += recv_length
                        current_time = time.time()

                        # ====== 数据解析测试 (可选) ======
                        # 如果你想看看前几个数字对不对，可以取消下面这行的注释 (注意：需要导入 struct 模块)
                        # import struct
                        # values = struct.unpack(f'<{recv_length//4}i', data[:recv_length//4*4])
                        # print(f"前几个ADC数据: {values[:4]}")
                        
                        # 每隔 1 秒打印一次统计信息，防止刷屏太快
                        if current_time - last_print_time >= 1.0:
                            elapsed = current_time - start_time
                            speed_kbps = (total_bytes / 1024) / elapsed
                            print(f"[Data] 已接收总计: {total_bytes} Bytes | "
                                  f"平均速度: {speed_kbps:.2f} KB/s | "
                                  f"刚收到的单包大小: {recv_length} Bytes")
                            last_print_time = current_time

                except ConnectionResetError:
                    print("\n[-] STM32 强行断开连接 (Connection Reset)")
                except Exception as e:
                    print(f"\n[-] 发生未知错误: {e}")
            
            print("[*] 重新进入监听状态...\n")

if __name__ == "__main__":
    try:
        start_tcp_server()
    except KeyboardInterrupt:
        print("\n[*] 脚本被手动终止")