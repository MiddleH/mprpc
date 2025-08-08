基于protobuf和muduo网络库实现的rpc网络通信框架

平台工具：vscode远程linux开发、cmake构建

项目内容：

1、使用muduo网络库作为rpc服务方的网络模块，提供高并发网络IO服务，提高服务处理效率

2、使用protobuf序列化和反序列化rpc服务以及其调用请求、参数、返回值，作为通信协议

3、使用zookeeper znode临时节点的发布，实现rpc服务方各服务方法的注册，协调rpc调用方和rpc服务方

4、设计异步日志缓冲队列，较高效率的记录服务运行信息

编译方式

cd build

rm -r *

cmake ..

make

通过命令行获取配置文件路径并从配置文件读取rpc服务方地址和zookeeper地址

命令行格式：./项目名 -i 配置文件路径

配置文件格式：
# rpc节点的IP地址
rpcserverip=127.0.0.1
# rpc节点的端口号
rpcserverport=8000
# zookeeper的IP地址
zookeeperip=127.0.0.1
# zookeeper的端口号
zookeeperport=2181
