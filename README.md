# sing-box-tray
一个windows托盘应用，用于裸核sing-box。
# 特征
应用无窗口只有托盘，左键切换代理开关（不设置代理服务器与端口，请提前自行设置），右键重启与退出菜单。
# 使用方法
1. 确保`path`中存在sing-box。
2. 将下载的exe与sing-box的配置文件放在一个目录中，当前目录即为sing-box的工作目录。
3. 启动方法：
    - 打开exe启动，可创建快捷方式。
    - 开机自启，按`Win + R`，输入`shell:startup`打开文件夹，放入快捷方式。
# 构建
```shell
windres resources.rc -O coff -o build/resources.o
g++ singboxtary.cpp build/resources.o -o build/sing-box-tray.exe -mwindows -lwininet -O3 -s
```
图标由[SagerNet/sing-box](https://github.com/SagerNet/sing-box)所有。
