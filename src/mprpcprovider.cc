#include "mprpcprovider.h"
#include "mprpcapplication.h"
#include "rpcheader.pb.h"
#include "logger.h"
#include "zookeeperutil.h"

// 发布rpc服务的函数接口
void MprpcProvider::NotifyService(google::protobuf::Service *service)
{
    ServiceInfo service_info;
    // 获取服务对象的描述信息
    const google::protobuf::ServiceDescriptor *pserviceDesc = service->GetDescriptor();
    // 获取服务的名字
    std::string service_name = pserviceDesc->name();

    LOG_INFO("notify service_name:%s", service_name.c_str());
    //  获取服务的方法数量
    int methodCnt = pserviceDesc->method_count();

    for (int i = 0; i < methodCnt; ++i)
    {
        // 存储服务的方法描述
        const google::protobuf::MethodDescriptor *pmethodDesc = pserviceDesc->method(i);
        std::string method_name = pmethodDesc->name();
        service_info.m_methodMap.insert({method_name, pmethodDesc});

        LOG_INFO("notify method_name:%s->%s", service_name.c_str(), method_name.c_str());
    }

    // 存储服务信息
    service_info.m_service = service;
    m_serviceMap.insert({service_name, service_info});
}
// 启动rpc服务节点，提供rpc远程网网络服务
void MprpcProvider::Run()
{
    std::string ip = MprpcApplication::GetInstance().GetConfig().Load("rpcserverip");
    uint16_t port = atoi(MprpcApplication::GetInstance().GetConfig().Load("rpcserverport").c_str());
    muduo::net::InetAddress address(ip, port);

    // 创建TcpServer对象
    muduo::net::TcpServer server(&m_eventloop, address, "MprpcProvider");
    // 设置连接和读写事件回调方法
    server.setConnectionCallback(std::bind(&MprpcProvider::onConnection, this, std::placeholders::_1));
    server.setMessageCallback(std::bind(&MprpcProvider::onMessage, this, std::placeholders::_1,
                                        std::placeholders::_2, std::placeholders::_3));
    // 设置工作线程数量
    server.setThreadNum(4);

    // 把当前rpc节点上要发布的服务全部注册到展开上，让rpc client可以在zk上发现服务
    ZkClient zkCli;
    zkCli.Start();
    // service_name为永久节点   method_name为临时节点
    for (auto &sp : m_serviceMap)
    {
        // /service_name
        std::string service_path = "/" + sp.first;
        zkCli.Create(service_path.c_str(), nullptr, 0);
        for (auto &mp : sp.second.m_methodMap)
        {
            // /service_name/method_name
            std::string method_path = service_path + "/" + mp.first;
            char method_path_data[128] = {0};
            sprintf(method_path_data, "%s:%d", ip.c_str(), port);
            //ZOO_EPHEMERAL 表示临时节点
            zkCli.Create(method_path.c_str(), method_path_data, strlen(method_path_data), ZOO_EPHEMERAL);
        }
    }

    std::cout << "MprpcProvider start service @ip:" << ip << " port:" << port << std::endl;
    LOG_INFO("MprpcProvider start service @%s:%d", ip.c_str(), port);

    // 启动网络服务
    server.start();
    m_eventloop.loop();
}

// 连接事件回调方法
// 连接在rpc服务调用请求处理并回复返回值后断开
void MprpcProvider::onConnection(const muduo::net::TcpConnectionPtr &conn)
{
    if (!conn->connected())
    {
        conn->shutdown();
    }
}

/*
RpcProvider和RpcConsumer之间协定通信的protobuf数据类型
定义proto的message类型，进行数据的序列化和反序列化包含
header_size + header_str(service_name + method_name + args_size) + args_str
*/

// 读写事件回调方法
// 接收到rpc服务调用请求时响应
void MprpcProvider::onMessage(const muduo::net::TcpConnectionPtr &conn,
                              muduo::net::Buffer *buffer, muduo::Timestamp time)
{
    // 远程调用请求的字符流
    std::string recv_buf = buffer->retrieveAllAsString();

    // 从字符流的前四个字节中读取header_size信息
    uint32_t header_size = 0;
    recv_buf.copy((char *)&header_size, 4, 0);
    std::string rpc_header_str = recv_buf.substr(4, header_size);
    mprpc::RpcHeader rpcHeader;

    std::string service_name;
    std::string method_name;
    uint32_t args_size;

    if (rpcHeader.ParseFromString(rpc_header_str))
    {
        // 数据头反序列化成功
        service_name = rpcHeader.service_name();
        method_name = rpcHeader.method_name();
        args_size = rpcHeader.args_size();
    }
    else
    {
        // 数据头反序列化失败
        LOG_ERR("rpc_header_str:%s parse error!", rpc_header_str.c_str());
        return;
    }

    // 获取rpc服务方法调用参数
    std::string args_str = recv_buf.substr(4 + header_size, args_size);

    // // 打印解析信息
    // std::cout << "==========================================" << std::endl;
    // std::cout << "header_size:" << header_size << std::endl;
    // std::cout << "rpc_header_str:" << rpc_header_str << std::endl;
    // std::cout << "service_name:" << service_name << std::endl;
    // std::cout << "method_name:" << method_name << std::endl;
    // std::cout << "args_str:" << args_str << std::endl;
    // std::cout << "==========================================" << std::endl;

    LOG_INFO("rpc call => %s->%s args:%s", service_name.c_str(), method_name.c_str(), args_str.c_str());

    // 获取service对象和method对象
    auto it = m_serviceMap.find(service_name);
    if (it == m_serviceMap.end())
    {
        LOG_ERR("%s is not exist!", service_name.c_str());
        return;
    }

    auto mit = it->second.m_methodMap.find(method_name);
    if (mit == it->second.m_methodMap.end())
    {
        LOG_ERR("%s:%s is not exist!", service_name.c_str(), method_name.c_str());
        return;
    }

    // 获取service对象
    google::protobuf::Service *service = it->second.m_service;
    // 获取method对象
    const google::protobuf::MethodDescriptor *methodDesc = mit->second;

    // 获取rpc方法调用的请求request和响应response参数对象
    google::protobuf::Message *request = service->GetRequestPrototype(methodDesc).New();
    if (!request->ParseFromString(args_str))
    {
        LOG_ERR("request parse error! content:%s", args_str.c_str());
        return;
    }
    google::protobuf::Message *response = service->GetResponsePrototype(methodDesc).New();

    // 给method方法的调用绑定一个closure回调函数
    google::protobuf::Closure *done =
        google::protobuf::NewCallback<MprpcProvider, const muduo::net::TcpConnectionPtr &, google::protobuf::Message *>(this, &MprpcProvider::SendRpcResponse, conn, response);
    // 根据远程rpc请求，调用当前rpc节点上发布的对应方法
    service->CallMethod(methodDesc, nullptr, request, response, done);
}

// closure的回调方法，用于序列化rpc响应及网络发送
void MprpcProvider::SendRpcResponse(const muduo::net::TcpConnectionPtr &conn, google::protobuf::Message *response)
{
    std::string response_str;
    if (response->SerializeToString(&response_str))
    {
        // 序列化成功后，通过网络将rpc方法执行的结果发送给调用方
        conn->send(response_str);
    }
    else
    {
        LOG_ERR("serialize response_str error!");
    }
    // rpcprovider主动断开连接
    conn->shutdown();
}