#include <iostream>
#include "user.pb.h"
#include "mprpcapplication.h"
#include "mprpcchannel.h"

int main(int argc, char **argv)
{
    // 程序启动后，调用mprpc框架的初始化函数
    MprpcApplication::Init(argc, argv);

    // 调用远程发布的rpc方法 Login
    fixbug::UserServiceRpc_Stub stub(new MprpcChannel());

    /*
    //rpc方法的请求参数
    fixbug::LoginRequest request;
    request.set_name("zhang san");
    request.set_password("123456");

    //rpc方法的响应
    fixbug::LoginResponse response;
    */
    // rpc方法的请求参数
    fixbug::RegisterRequest request;
    request.set_userid(1);
    request.set_name("li si");
    request.set_password("123456");

    // rpc方法的响应
    fixbug::RegisterResponse response;

    // MprpcController记录rpc调用执行的错误信息
    MprpcController controller;

    stub.Register(&controller, &request, &response, nullptr);

    // 判断rpc方法调用是否成功
    if (controller.Failed())
    {
        // 失败
        std::cout << controller.ErrorText() << std::endl;
    }
    else
    {
        // 成功
        // 一次rpc调用完成读取调用结果
        if (response.result().err() == 0)
        {
            std::cout << "rpc register response success:" << response.success() << std::endl;
        }
        else
        {
            std::cout << "rpc register response errmsg:" << response.result().errmsg() << std::endl;
        }
    }

    return 0;
}