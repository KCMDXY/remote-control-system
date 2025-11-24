#include "pch.h"
#include "ServerSocket.h"

//CServerSocket server;
//定义变量；一开始用来理解封装套接字的变量定义的，后来加入了单例的实现，此时就不能在类内的.cpp文件中定义实例了。

CServerSocket*CServerSocket::m_instance = NULL;//定义一下并且指针置空，只是为了满足头文件中的声明

CServerSocket::CHelper CServerSocket::m_CHelper;//变量所属的类 + 变量所属的对象
//所有类对象声明以后，对象内部都会存在这样一个m_CHelper对象，也意味着实例可以进行套接字的获取与销毁

//CServerSocket* pserver = CServerSocket::getInstance();
//用于展示使用静态成员函数的方法（具体实现原理就是虚拟类实例对象对类内静态函数进行调用）
