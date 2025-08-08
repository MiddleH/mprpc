#pragma once

#include <semaphore>
#include <zookeeper/zookeeper.h>
#include <string>

class ZkClient
{
    public:
    ZkClient();
    ~ZkClient();
    //zkclient启动连接zkserver
    void Start();
    //在zkserver上指定的path创建znode节点
    void Create(const char *path,const char *data,int datalen,int state=0);
    //根据指定的znode节点路径，返回znode节点的值
    std::string GetData(const char *path);
    private:
    //zk的客户端句柄
    zhandle_t *m_zhandle;
};