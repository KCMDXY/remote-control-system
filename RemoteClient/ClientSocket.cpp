#include "pch.h"
#include "ClientSocket.h"


CClientSocket* CClientSocket::m_instance = NULL;//定义一下并且指针置空，只是为了满足头文件中的声明

CClientSocket::CHelper CClientSocket::m_CHelper;//变量所属的类 + 变量所属的对象
//所有类对象声明以后，对象内部都会存在这样一个m_CHelper对象，也意味着实例可以进行套接字的获取与销毁

CClientSocket* pclient = CClientSocket::getInstance();
//用于展示使用静态成员函数的方法（具体实现原理就是虚拟类实例对象对类内静态函数进行调用）