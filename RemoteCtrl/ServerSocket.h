#pragma once

#include "pch.h"
#include "framework.h"//网络编程的头文件


class CServerSocket
{
public:
	CServerSocket() {
		if (InitSockEnv() == false) {
			MessageBox(NULL, _T("无法初始化套接字环境，请检查网络设置！"), _T("初始化错误！"), MB_OK | MB_ICONERROR);
			exit(0);//如果套接字环境初始化都错误，程序也没有运行下去的必要了，直接弹出窗口进行报错并退出程序即可。
		}
	};
	~CServerSocket() {
		WSACleanup();//由于析构函数的特性，其内部的内容在外部定义的类成员的生命周期内仅会被运行一次
		//与WSAStartup()成对出现，清除网络用
	};//在析构函数中，一定要确保关闭网络函数被调用

	BOOL InitSockEnv() {
		WSADATA data;
		if (WSAStartup(MAKEWORD(1, 1), &data) != 0) {
			return false;
		}
		return true;
		//WSAStartup：启动 Winsock 库，MAKEWORD(1,1)指定使用 Winsock 1.1 版本（兼容基础 TCP/IP 功能），&data用于接收初始化结果。
	}//初始化套接字的函数

};

extern CServerSocket server;
/*
声明外部变量，具体声明是在.cpp文件中，但是直接我们引用时只会引入头文件，
所以需要在头文件中声明在他的.cpp文件中包含一个变量，这样引用他的程序也能使用.cpp文件中定义的变量了
*/

