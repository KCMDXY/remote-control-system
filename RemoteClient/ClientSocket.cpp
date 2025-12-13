#include "pch.h"
#include "ClientSocket.h"


CClientSocket* CClientSocket::m_instance = NULL;//定义一下并且指针置空，只是为了满足头文件中的声明

CClientSocket::CHelper CClientSocket::m_CHelper;//变量所属的类 + 变量所属的对象
//所有类对象声明以后，对象内部都会存在这样一个m_CHelper对象，也意味着实例可以进行套接字的获取与销毁

CClientSocket* pclient = CClientSocket::getInstance();
//用于展示使用静态成员函数的方法（具体实现原理就是虚拟类实例对象对类内静态函数进行调用）



// 功能：根据Winsock错误码，获取对应的系统错误描述字符串
std::string GetErrInfo(int wsaErrCode) {
	std::string ret;
	LPVOID lpMsgBuf = NULL; // 存储错误信息的缓冲区

	// 调用系统API格式化错误信息：
	// FORMAT_MESSAGE_FROM_SYSTEM：从系统获取错误描述
	// FORMAT_MESSAGE_ALLOCATE_BUFFER：自动分配缓冲区
	FormatMessage(
		FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_ALLOCATE_BUFFER,
		NULL,
		wsaErrCode, // 传入Winsock错误码
		MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT), // 使用系统默认语言
		(LPTSTR)&lpMsgBuf, // 接收错误信息的缓冲区
		0,
		NULL
	);
	ret = (char*)lpMsgBuf; // 将缓冲区内容转为string
	LocalFree(lpMsgBuf); // 释放系统分配的缓冲区，避免内存泄漏
	return ret;
}