#pragma once
#include "google/protobuf/service.h"
#include <muduo/net/TcpServer.h>
#include <muduo/net/EventLoop.h>
#include <muduo/net/InetAddress.h>
#include <muduo/net/TcpConnection.h>
#include <string>
#include <functional>
#include "google/protobuf/descriptor.h"
#include "google/protobuf/message.h"
#include <unordered_map>

// 负责发布rpc服务的网络对象类
class MprpcProvider
{
public:
    // 发布rpc服务的函数接口
    void NotifyService(google::protobuf::Service *service);
    // 启动rpc服务节点，提供rpc远程网网络服务
    void Run();

private:
    // EventLoop
    muduo::net::EventLoop m_eventloop;

    // 服务类型信息
    struct ServiceInfo
    {
        // 服务对象
        google::protobuf::Service *m_service;
        // 存储服务对象的服务方法
        std::unordered_map<std::string, const google::protobuf::MethodDescriptor *> m_methodMap;
    };
    // 存储服务对象的信息
    std::unordered_map<std::string, ServiceInfo> m_serviceMap;

    // 连接事件回调方法
    void onConnection(const muduo::net::TcpConnectionPtr &);
    // 读写事件回调方法
    void onMessage(const muduo::net::TcpConnectionPtr &,
                   muduo::net::Buffer *, muduo::Timestamp);

    // closure的回调方法，用于序列化rpc响应及网络发送
    void SendRpcResponse(const muduo::net::TcpConnectionPtr &, google::protobuf::Message *);
};