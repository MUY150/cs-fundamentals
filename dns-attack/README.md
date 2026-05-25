# DNS Spoofing Attack

DNS 欺骗攻击实验：构造虚假 DNS 响应包，利用 source port 猜测和 transaction ID 字典攻击，向受害者注入伪造的域名解析结果。

**攻击流程：**
1. Python (scapy) 随机生成查询域名，构造 query/reply 数据包模板
2. C 程序读取模板，循环发送 query 并爆刷 reply（穷举 ~55000 个 transaction ID）

**构成：**
- `dns_attack.c` — raw socket 发包引擎，自定义 IP/UDP/DNS header 结构，自实现 UDP checksum
- `general_dns.py` — scapy 构造 DNS 查询/响应包模板

**编译运行（需 root + libnet + libpcap）：**
```bash
gcc -lpcap dns_attack.c -o dns_attack
sudo python3 general_dns.py    # 生成包模板
sudo ./dns_attack              # 开始攻击
```

**技术点：** raw socket 编程、DNS 协议细节（header/query/answer/authority section）、UDP checksum 手动计算、scapy 数据包构造。
