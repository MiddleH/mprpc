#include "mprpcchannel.h"
#include "rpcheader.pb.h"
#include "mprpcapplication.h"
#include "zookeeperutil.h"
#include <string>
#include <arpa/inet.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <error.h>
#include <netinet/in.h>
#include <unistd.h>

// 所有通过stub代理对象调用的rpc方法都调用CallMethod，统一做调用的数据序列化和网络发送
void MprpcChannel::CallMethod(const google::protobuf::MethodDescriptor *method,
                              google::protobuf::RpcController *controller,
                              const google::protobuf::Message *request,
                              google::protobuf::Message *response,
                              google::protobuf::Closure *done)
{
    /*
    传输格式header_size + service_nama + method_name + args_size + args
    */
    const google::protobuf::ServiceDescriptor *serviceDesc = method->service();
    // service_name
    std::string service_name = serviceDesc->name();
    // method_name
    std::string method_name = method->name();

    // 获取参数的序列化字符串长度 args_size
    // args
    std::string args_str;
    uint32_t args_size = 0;
    if (request->SerializeToString(&args_str))
    {
        args_size = args_str.size();
    }
    else
    {
        controller->SetFailed("serialize request error!");
        return;
    }
    // 定义rpc请求的header
    mprpc::RpcHeader rpcHeader;
    rpcHeader.set_service_name(service_name);
    rpcHeader.set_method_name(method_name);
    rpcHeader.set_args_size(args_size);

    std::string rpc_header_str;
    uint32_t header_size = 0;
    if (rpcHeader.SerializeToString(&rpc_header_str))
    {
        header_size = rpc_header_str.size();
    }
    else
    {
        controller->SetFailed("serialize header error!");
        return;
    }

    // 组织rpc请求的字符串
    std::string send_rpc_str;
    // 存入header_size
    send_rpc_str.insert(0, std::string((char *)&header_size, 4));
    // 存入header_str
    send_rpc_str += rpc_header_str;
    // 存入args_str
    send_rpc_str += args_str;

    // 打印解析信息
    std::cout << "==========================================" << std::endl;
    std::cout << "header_size:" << header_size << std::endl;
    std::cout << "rpc_header_str:" << rpc_header_str << std::endl;
    std::cout << "service_name:" << service_name << std::endl;
    std::cout << "method_name:" << method_name << std::endl;
    std::cout << "args_str:" << args_str << std::endl;
    std::cout << "==========================================" << std::endl;

    // 使用tcp编程，发送rpc方法的远程调用请求
    int clientfd = socket(AF_INET, SOCK_STREAM, 0);
    if (-1 == clientfd)
    {
        char errTxt[256] = {0};
        sprintf(errTxt, "create socket error! errno:%d", errno);
        controller->SetFailed(errTxt);
        return;
    }

    // 读取rpcserver信息
    // std::string ip = MprpcApplication::GetInstance().GetConfig().Load("rpcserverip");
    // uint32_t port = atoi(MprpcApplication::GetInstance().GetConfig().Load("rpcserverport").c_str());

    ZkClient zkCil;
    zkCil.Start();
    std::string method_path="/"+service_name+"/"+method_name;
    std::string host_data=zkCil.GetData(method_path.c_str());
    if(host_data=="")
    {
        controller->SetFailed(method_path+" is not exist!");
        return;
    }

    int indx=host_data.find(":");
    if(indx==-1)
    {
        controller->SetFailed(method_path+" address is invalid!");
        return;
    }

    std::string ip=host_data.substr(0,indx);
    uint16_t port=atoi(host_data.substr(indx+1,host_data.size()-indx).c_str());

    struct sockaddr_in server_addr;
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(port);
    server_addr.sin_addr.s_addr = inet_addr(ip.c_str());

    // 连接rpc服务节点
    if (-1 == connect(clientfd, (struct sockaddr *)&server_addr, sizeof(server_addr)))
    {
        char errTxt[256] = {0};
        sprintf(errTxt, "connect error! errno:%d", errno);
        controller->SetFailed(errTxt);
        close(clientfd);
        return;
    }

    // 发送rpc请求
    if (-1 == send(clientfd, send_rpc_str.c_str(), send_rpc_str.size(), 0))
    {
        char errTxt[256] = {0};
        sprintf(errTxt, "send ruquest error! errno:%d", errno);
        controller->SetFailed(errTxt);
        close(clientfd);
        return;
    }

    // 接收rpc请求的响应值
    char recv_buf[1024] = {0};
    int recv_size = 0;
    if (-1 == (recv_size = recv(clientfd, recv_buf, 1024, 0)))
    {
        char errTxt[256] = {0};
        sprintf(errTxt, "recv response error! errno:%d", errno);
        controller->SetFailed(errTxt);
        close(clientfd);
        return;
    }

    // 反序列化rpc调用的响应数据
    if (!response->ParseFromArray(recv_buf, recv_size))
    {
        char errTxt[512] = {0};
        sprintf(errTxt, "parse response error! response_str:%s", recv_buf);
        controller->SetFailed(errTxt);
        close(clientfd);
        return;
    }
    close(clientfd);
}