# DFA Lexical Checker

基于确定的有限状态自动机（DFA）实现英文单词词法合法性检验。从 6000 个正确英文单词构建 DFA，检测输入文本中不在词典中的"非法"单词。

**原理：** 将所有词典单词插入 DFA 形成前缀树（trie），共享公共前缀以压缩状态数。检测时沿字符边转移，读完单词后检查是否停留在终态。

**核心类：**
- `State` — 状态节点，维护字符到下一状态的转移表 + 终态标记
- `DFA` — 自动机主体，`add_word()` 构建树，`is_word_in_dfa()` 查询，`detect_errors()` 检测全文本

**编译运行：**
```bash
# Visual Studio 编译，或
cl /EHsc dfa.cpp /Fe:dfa.exe
./dfa.exe
```

**测试数据：** `word6000.csv` 为 6000 词词典，`test.txt` 含正常英文文本。

**技术点：** 确定有限自动机（DFA）实现、前缀树（trie）构建、词法分析基础。
