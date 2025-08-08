#include <iostream>
#include <string>
#include "user.pb.h"
#include "mprpcapplication.h"
#include "logger.h"

/*
UserServic原来是一个本地服务，提供进程内的本地方法
*/

class UserService : public fixbug::UserServiceRpc
{
    bool Login(std::string name, std::string pwd)
    {
        std::cout << "doing local service : login" << std::endl;
        std::cout << "name:" << name << " " << "passord:" << pwd << std::endl;
        return true;
    };

    bool Register(uint32_t id, std::string name, std::string pwd)
    {
        std::cout << "doing local service : register" << std::endl;
        std::cout << "[" << id << "]" << "name:" << name << " " << "passord:" << pwd << std::endl;
        return true;
    }

    void Login(google::protobuf::RpcController *controller,
               const ::fixbug::LoginRequest *request,
               ::fixbug::LoginResponse *response,
               ::google::protobuf::Closure *done)

    {
        bool login_result = Login(request->name(), request->password());

        fixbug::ResultCode *result = response->mutable_result();
        result->set_err(0);
        result->set_errmsg("login success");
        response->set_success(login_result);
        done->Run();
    };
    void Register(google::protobuf::RpcController *controller,
                  const ::fixbug::RegisterRequest *request,
                  ::fixbug::RegisterResponse *response,
                  ::google::protobuf::Closure *done)
    {
        bool register_result=Register(request->userid(),request->name(),request->password());
        fixbug::ResultCode *result=response->mutable_result();
        result->set_err(0);
        result->set_errmsg("register error");
        response->set_success(register_result);

        done->Run();
    }
};

int main(int argc, char **argv)
{
    MprpcApplication::Init(argc, argv);

    MprpcProvider provider;
    provider.NotifyService(new UserService());

    provider.Run();

    return 0;
}