#pragma once

#include "pch.h"
#include "framework.h"//网络编程的头文件


class CServerSocket
{
public:
	static CServerSocket* getInstance() {
		if (m_instance == NULL) {
			/*静态函数可以全局访问，静态函数没有this指针，
			所以无法直接访问成员变量m_instacne,那么我们需要将m_instance也定义为static，这样即可直接访问*/
			m_instance = new CServerSocket();
		}/*m_instance变量new了构造函数，但是没有delete，所以析构函数不会被调用，那么带来的问体就是如果我在外部通过类名 + :: + getInstance()
		 调用获取套接字时就不会合法销毁资源，这是不能被允许的，不报错但也要解决。*/
		return m_instance;
	}
	/*拿取套接字内容函数，定义为公有静态函数，那么在外部就可以通过类名加::加函数名调用，
	虚拟实例调用函数可以避免因为不能定义实例而导致的类内部所有函数都无法使用的状况发生。*/	

	bool InitSocket() {
		//PF_INET：使用 IPv4 地址族; SOCK_STREAM 为TCP协议，可靠传输适合当前项目
		if (m_sock == -1) {
			return false;
		}//TPDO:校验
		sockaddr_in  serv_adr, client_adr;//创建一个IPV4地址族的变量
		memset(&serv_adr, 0, sizeof(serv_adr));//使用前将地址全部初始化为0防止干扰
		serv_adr.sin_family = AF_INET;//指定地址族为 IPv4（与PF_INET对应）
		serv_adr.sin_addr.s_addr = INADDR_ANY;//绑定到当前主机的所有可用 IP 地址（服务端通常用这个值，接收任意 IP 的客户端连接）
		serv_adr.sin_port = htons(9527);
		//绑定
		if (bind(m_sock, (sockaddr*)&serv_adr, sizeof(serv_adr)) == -1) {
			return false;
		}//强制数据类型转换；也要检验是否合法
		if (listen(m_sock, 1)) {
			return false;
		}//监听端一般只有一个人，也就是控制方不会有很多人
		return true;
	}
	/*校验套接字初始化合格与否的函数*/

	bool AcceptClient() {
		sockaddr_in client_adr;
		int cli_sz = sizeof(client_adr);
		m_client = accept(m_sock,(sockaddr*)&client_adr,&cli_sz);//通过套接字获取客户端
		if (m_client == -1)return false;
		return true;
		//recv(client, buffer, sizeof(buffer), 0);
		//send(client, buffer, sizeof(buffer), 0);
	}
	/*获取客户端的函数*/

	int DealCommand() {
		if (m_client == -1)return false;
		char buffer[1024] = "";
		while (true) {
			int len = recv(m_client, buffer, sizeof(buffer), 0);
			if (len <= 0) {
				return -1;
			}
			//TODO:处理命令
		}
	}
	/*校验客户端是否正确的函数*/

	bool Send(const char* pData, int nSize) {
		if (m_client == -1)return false;
		return send(m_client, pData, nSize, 0) > 0;
	}

private:
//将新增类实例所需要的函数定义成私有，那么非类内部代码定义实例就会报错而无法定义成功，这就叫单例。

	SOCKET m_sock;//存放套接字
	SOCKET m_client;//存放客户端

	CServerSocket& operator-(const CServerSocket& ss) {}; 
	//赋值运算符重载函数，这里是私有成员（结合单例模式，禁止对象赋值，避免多实例）
	
	CServerSocket(const CServerSocket& ss) {
		m_sock = ss.m_sock;
		m_client = ss.m_client;//初始化
	};
	//拷贝构造函数，同样是私有成员（单例模式下禁止对象拷贝，确保唯一实例）

	CServerSocket() {
		m_client = INVALID_SOCKET;//初始化
		if (InitSockEnv() == false) {
			MessageBox(NULL, _T("无法初始化套接字环境，请检查网络设置！"), _T("初始化错误！"), MB_OK | MB_ICONERROR);
			exit(0);//如果套接字环境初始化都错误，程序也没有运行下去的必要了，直接弹出窗口进行报错并退出程序即可。
		}
		m_sock = socket(PF_INET, SOCK_STREAM, 0);//初始化
	};
	//确保套接字初始化函数在main函数前被调用

	~CServerSocket() {
		closesocket(m_sock);//在项目结束之前，服务器理应处于工作状态，那么在此之前客户端资源都不应被关闭
		WSACleanup();//由于析构函数的特性，其内部的内容在外部定义的类成员的生命周期内仅会被运行一次
		//与WSAStartup()成对出现，清除网络用
	};
	//析构函数，在main函数后被调用

	BOOL InitSockEnv() {
		WSADATA data;
		if (WSAStartup(MAKEWORD(1, 1), &data) != 0) {
			return false;
		}
		return true;
		//WSAStartup：启动 Winsock 库，MAKEWORD(1,1)指定使用 Winsock 1.1 版本（兼容基础 TCP/IP 功能），&data用于接收初始化结果。
	}
	//初始化网络连接的函数，之后才是获取套接字的操作流程

	static void releaseInstance() {
		if (m_instance != NULL) {
			CServerSocket* tmp = m_instance;
			m_instance = NULL;
			delete tmp;
		}
	}
	//用于销毁m_instance套接字资源的静态函数

	static CServerSocket* m_instance;//声明，意味着需要在.cpp文件中定义，否则会报错
	class CHelper {
	public:
		CHelper() {
			CServerSocket::getInstance();
		}
		~CHelper() {
			CServerSocket::releaseInstance();
		}
	};
	static CHelper m_CHelper;
	//他是一个类中类，主要用于实例化时的构造析构调用getInstance、releaseInstance函数，确保套接字资源的初始化与释放

};


//extern CServerSocket server;
/*
声明外部变量，具体声明是在.cpp文件中，但是直接我们引用时只会引入头文件，
所以需要在头文件中声明在他的.cpp文件中包含一个变量，这样引用他的程序（如main函数）也能使用.cpp文件中定义的变量了
*/








