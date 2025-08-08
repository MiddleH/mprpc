#include "mprpcapplication.h"
#include <iostream>
#include <unistd.h>
#include <string>

MprpcConfig MprpcApplication::m_config;

void ShowArgHelp()
{
    std::cout << "format : command -i <configfile>" << std::endl;
}

// 初始化框架
void MprpcApplication::Init(int argc, char **argv)
{
    if (argc < 2)
    {
        ShowArgHelp();
        exit(EXIT_FAILURE);
    }
    std::string config_file;
    int c = 0;
    while ((c = getopt(argc, argv, "i:")) != -1)
    {
        switch (c)
        {
        case 'i':
            config_file = optarg;
            break;
        case '?':
            ShowArgHelp();
            exit(EXIT_FAILURE);
            break;
        case ':':
            ShowArgHelp();
            exit(EXIT_FAILURE);
            break;
        default:
            break;
        }
    }

    // 开始加载配置文件
    m_config.LoadConfigFile(config_file.c_str());
}

MprpcApplication &MprpcApplication::GetInstance()
{
    static MprpcApplication app;
    return app;
}

// 返回配置信息
MprpcConfig &MprpcApplication::GetConfig()
{
    return m_config;
}