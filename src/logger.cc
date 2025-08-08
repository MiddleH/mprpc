#include "logger.h"
#include <iostream>
#include <time.h>

Logger& Logger::GetInstance()
{
    static Logger logger;
    return logger;
}

Logger::Logger()
{
    //启动向磁盘写入的线程
    std::thread writeLogTask([&](){
        for(;;)
        {
            //获取当前日期
            time_t now=time(nullptr);
            tm *nowtm =localtime(&now);

            char file_name[128]={0};
            sprintf(file_name,"%d-%d-%d-log.txt",nowtm->tm_year+1900,nowtm->tm_mon+1,nowtm->tm_mday);

            //如果存在打开相应文件，不存在则创建相应文件
            FILE *pf=fopen(file_name,"a+");
            if(pf==nullptr)
            {
                std::cout<<"logger file : <"<<file_name<<"> open error!"<<std::endl;
                exit(EXIT_FAILURE);
            }

            //获取日志信息
            std::string msg=m_lockQueue.Pop();

            char time_buf[128]={0};
            sprintf(time_buf,"%d:%d:%d=>[%s]",
                nowtm->tm_hour,
                nowtm->tm_min,
                nowtm->tm_sec,
                (m_loglevel==INFO ? "info":"error"));
            msg.insert(0,time_buf);
            msg.append("\n");
            //写入相应文件中
            fputs(msg.c_str(),pf);

            fclose(pf);
        }
    });
    //设置分离线程
    writeLogTask.detach();
}
// 设置日志级别
void Logger::SetLogLevel(LogLevel level)
{
    m_loglevel=level;
}
// 写入日志缓冲队列
void Logger::Log(std::string msg)
{
    m_lockQueue.push(msg);
}