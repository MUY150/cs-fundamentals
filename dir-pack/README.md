# Directory Pack

自实现目录打包与还原工具，不依赖 tar/zip 等外部格式。支持递归目录结构、文件元数据（权限、所有者、时间戳）的完整保存与恢复。

**压缩模式**：遍历目录树，序列化每个文件的 inode 信息（st_mode、st_uid、st_size、时间戳等）写入头部索引表，再拼接文件数据体，生成单个 `.txt` 归档文件。

**解压模式**：从归档文件解析头部结构，按目录树重建目录和文件，并通过 `chown`/`chmod`/`utime` 恢复原始元数据。

**使用：**
```bash
g++ DirPack.cpp -o DirPack
./DirPack -c /path/to/source [/path/to/output]   # 压缩
./DirPack -d archive_file /path/to/extract       # 解压
```

**技术点：** 文件系统遍历、inode 元数据序列化、自定义归档格式设计、`stat`/`chown`/`chmod`/`utime` 系统调用。
