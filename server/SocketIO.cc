#include "SocketIO.hpp"
#include <ljc.h>

namespace wd
{
int SocketIO::readn(char *buff, int len)
{
    int left = len;
    char *pbuf = buff;
    while(left > 0){
        int ret = recv(_fd, pbuf, left, 0);
        if(ret == -1 && errno == EINTR){
            continue;
        } else if(ret == -1){
            perror("[SocketIO] recv error");
            return ret;
        } else if(ret == 0){
            printf("[SocketIO] 连接关闭，已读取%d字节\n", len - left);
            return len - left;
        } else {
            left -= ret;
            pbuf += ret;
            printf("[SocketIO] 读取%d字节，剩余%d字节\n", ret, left);
        }
    }
    return len;
}

int SocketIO::sendn(const char *buff, int len)
{
    int left = len;
    const char *pbuf = buff;
    while(left > 0){
        int ret = send(_fd, pbuf, left, 0);
        if(ret < 0){
            perror("[SocketIO] send error");
            return ret;
        } else {
            left -= ret;
            pbuf += ret;
            printf("[SocketIO] 发送%d字节，剩余%d字节\n", ret, left);
        }
    }
    return len;
}

int SocketIO::readline(char *buff, int maxlen)
{
    int left = maxlen - 1;
    char *pbuf = buff;
    int total = 0;
    while(left > 0){
        int ret = recvPeek(pbuf, left);
        for(int i = 0; i < ret; ++i)
        {
            if(pbuf[i] == '\n'){
                int sz = i + 1;
                ret = readn(pbuf, sz);
                total += ret;
                pbuf[i] = '\0';
                return total;
            }
        }
        ret = readn(pbuf, ret);
        left -= ret;
        pbuf += ret;
        total += ret;
    }
    buff[maxlen - 1] = '\0';
    return maxlen - 1;
}

int SocketIO::recvPeek(char *buff, int maxlen) const
{
    int ret = 0;
    do {
        ret = recv(_fd, buff, maxlen, MSG_PEEK);
    }
    while(ret == -1 && errno == EINTR);
    if(ret < 0){
        perror("recv");
    }
    return ret;
}



}