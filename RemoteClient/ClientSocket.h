#pragma once
#pragma pack(push)
#pragma pack(1)  //先清空pack状态，再设置为1

#include "pch.h"
#include "framework.h"//网络编程的头文件
#include <string>
#include <vector>

//包结构体
class CPacket
{
public:
	CPacket() :sHead(0), nLength(0), sCmd(0), sSum(0) {}
	CPacket(const CPacket& pack) {
		sHead = pack.sHead;
		nLength = pack.nLength;
		sCmd = pack.sCmd;
		strData = pack.strData;
		sSum = pack.sSum;
	}//复制构造函数

	//打包包的函数
	CPacket(WORD nCmd, const byte* pData, size_t nSize) {
		sHead = 0xFEFF;
		nLength = (DWORD)(nSize + 4);//包长度为数据长度+控制命令长度+检验和长度
		sCmd = nCmd;//控制命令，可以自由编号，比如说打包包命令我就定义为1号命令
		if (nSize > 0)
		{	//只有当有数据时才需要进行打包，否则数据字符串清空
			strData.resize(nSize);
			memcpy((void*)strData.c_str(), pData, nSize);
		}
		else {
			strData.clear();
		}
		sSum = 0;
		for (size_t j = 0; j < strData.size(); j++) {
			sSum += byte(strData[j]) & 0xFF;
		}
	}

	//解析包的函数
	CPacket(const byte* pData, size_t& nSize) :sHead(0), nLength(0), sCmd(0), sSum(0) {
		size_t i = 0;
		for (; i < nSize; i++) {
			if (*(WORD*)(pData + i) == 0xFEFF) {
				sHead = *(WORD*)(pData + i);
				i += 2;//防止出现前两个十六进制其实是FE FF，但是如果数据报的长度就是2个字节，所以此时解析后边的数据报长度就会出错
				break; //所以如果符合也要加2，这样出循环后，如果i>=nSize（nSize==2），就说明还是找不到包头
			}
		}
		if (i + 4 + 2 + 2 >= nSize) {//包数据可能不全，或者包头未能全部接收到
			nSize = 0;
			return;
			//如果i大于数据报长度，说明前边的循环没有在检验到包头后就退出，说明端口号不是目的端口号，数据报不是目的设备发出的，要舍弃
		}
		nLength = *(WORD*)(pData + i);//此时nLength在端口号后边，也就是固定位sHead后边、包长度标志位的地方
		i += 4;
		if (nLength + i > nSize) { //包未完全接收到，就返回，解析失败
			nSize = 0;
			return;
		}
		sCmd = *(WORD*)(pData + i);//提取控制命令的内容
		i += 2;//同时i向后移动两位
		if (nLength > 4) {
			strData.resize(nLength - 2 - 2);//减去控制命令和检验和剩下的就是包的数据内容
			memcpy((void*)strData.c_str(), pData + i, nLength - 4);
			i += nLength - 4;
		}
		sSum = *(WORD*)(pData + i);//提取检验和内容
		i += 2;//i向后移两位
		WORD sum = 0;
		for (size_t j = 0; j < strData.size(); j++) {
			sum += byte(strData[j]) & 0xFF;
		}
		if (sum == sSum) {
			nSize = i;//head2 length4 data...
			return;
		}
	}
	~CPacket() {}
	//类赋值运算符函数重构
	CPacket& operator=(const CPacket& pack) {
		if (this != &pack) {
			sHead = pack.sHead;
			nLength = pack.nLength;
			sCmd = pack.sCmd;
			strData = pack.strData;
			sSum = pack.sSum;
		}
		return *this;//如果自己等于自己，那么直接返回自己不用赋值。
	}

	//获取包数据大小
	int Size() {
		return nLength + 6;
	}

	//获取整个包的数据
	const char* Data() {
		strOut.resize(nLength + 6);
		byte* pData = (byte*)strOut.c_str();//用指针指向strOut字符串数组，pData临时指针用于指向strOut复制包数据进去
		*(WORD*)pData = sHead; pData += 2;
		*(DWORD*)pData = nLength; pData += 4;
		*(WORD*)pData = sCmd; pData += 2;
		memcpy(pData, strData.c_str(), strData.size()); pData += strData.size();
		*(WORD*)pData = sSum;
		return strOut.c_str();
	}

public:
	WORD sHead;//固定位FE FF  2
	DWORD nLength;//包长度 4
	WORD sCmd;//控制命令  2
	std::string strData;//包数据（仅包括包的数据部分）,程序中其实它相当于一个缓冲区（存任何数据都可以）
	WORD sSum;//检验和  2
	std::string strOut;//用于存放整个包的数据（包括固定位、长度、控制命令等等）
};
#pragma pack(pop) //将pack出栈，清空

//鼠标状态结构体
typedef struct MouseEvent {
	MouseEvent() {
		nAction = 0;
		nButton = -1;
		ptXY.x = 0;//点结构体类型的变量，自身就有x、y的属性
		ptXY.y = 0;
	}
	WORD nAction;//点击、移动、双击
	WORD nButton;//左键、右键、中键
	POINT ptXY;//坐标
}MOUSEEV, * PMOUSEEV;

//声明函数：功能：根据Winsock错误码，获取对应的系统错误描述字符串
std::string GetErrInfo(int wsaErrCode);


class CClientSocket
{
public:
	/*拿取套接字内容函数，定义为公有静态函数，那么在外部就可以通过类名加::加函数名调用，
	虚拟实例调用函数可以避免因为不能定义实例而导致的类内部所有函数都无法使用的状况发生。*/
	static CClientSocket* getInstance() {
		if (m_instance == NULL) {
			/*静态函数可以全局访问，静态函数没有this指针，
			所以无法直接访问成员变量m_instacne,那么我们需要将m_instance也定义为static，这样即可直接访问*/
			m_instance = new CClientSocket();
		}/*m_instance变量new了构造函数，但是没有delete，所以析构函数不会被调用，那么带来的问体就是如果我在外部通过类名 + :: + getInstance()
		 调用获取套接字时就不会合法销毁资源，这是不能被允许的，不报错但也要解决。*/
		return m_instance;
	}

	// 功能：初始化客户端套接字并连接指定IP的服务端
	bool InitSocket(const std::string& strIPAddress) {
		if (m_sock != INVALID_SOCKET) CloseSock();//重置客户端套接字
		m_sock = socket(PF_INET, SOCK_STREAM, 0);//初始化;  客户端不能在构造函数中初始化，这样一旦控制端断开网络连接他就丢失了
		if (m_sock == -1) return false; // 若套接字未初始化，直接返回失败

		sockaddr_in serv_addr; // 服务端地址结构体
		memset(&serv_addr, 0, sizeof(serv_addr)); // 初始化地址结构体为0
		serv_addr.sin_family = AF_INET; // 设置地址族为IPv4
		
		serv_addr.sin_addr.s_addr = inet_addr(strIPAddress.c_str());// 将字符串格式的IP地址转换为网络字节序的IP地址
		serv_addr.sin_port = htons(9527); // 设置服务端端口（9527），转换为网络字节序
		// 校验IP地址是否合法（若转换失败，inet_addr返回INADDR_NONE）
		if (serv_addr.sin_addr.s_addr == INADDR_NONE) {
			AfxMessageBox(_T("指定的IP地址，不存在！")); // 提示IP无效
			return false;
		}
		// 发起TCP连接请求：参数为套接字、服务端地址、地址长度
		int ret = connect(m_sock, (sockaddr*)&serv_addr, sizeof(serv_addr));
		if (ret == -1) { 
			AfxMessageBox(_T("连接失败！"));
			// 打印错误码与错误信息（WSAGetLastError获取套接字错误码,系统级错误码获取函数）
			TRACE("连接失败：%d %s\r\n", WSAGetLastError(), GetErrInfo(WSAGetLastError()).c_str());
			return false;
		}
		return true; 
	}


#define BUFFER_SIZE 4096
	/*关于包的设置，也就是说本地进行数据报缓存的设计思路为尽量适中；
	包的构成：包头，长度，命令，检验。包头一般包含4位端口号（用于在公网上找寻目的设备）。*/

	/*校验客户端是否正确的函数*/
	int DealCommand() {
		TRACE("come in ?\r\n");
		if (m_sock == -1) return -1;//如果客户端解析失败
		//char buffer[1024] = "";
		char* buffer = m_buffer.data();//最大可缓存4K大小的包
		if (buffer == NULL) {
			TRACE("内存不足\r\n");
			return -2;
		}
		memset(buffer, 0, BUFFER_SIZE);
		size_t index = 0;//记录数据报总长度
		while (true) {
			size_t len = recv(m_sock, buffer + index, BUFFER_SIZE - static_cast<size_t>(index), 0);
			if (len <= 0) {
				delete[]buffer;
				return -1;
			}
			//TODO:处理命令
			index += len;
			len = index;
			m_packet = CPacket((byte*)buffer, len);
			if (len > 0) { //如果数据解析成功
				memmove(buffer, buffer + len, BUFFER_SIZE - len);//buffer是临时变量，用完要让他依次前移覆盖用过的地方方便下次使用
				index -= len;
				delete[]buffer;
				TRACE("client_m_packet.sCmd %d\r\n", m_packet.sCmd);
				return  m_packet.sCmd;
			}
		}
		delete[]buffer;
		return -1;//意外情况就返回-1（也就是数据解析失败）
	}

	//发送包函数（需要自己指定包内容与大小）
	bool Send(const char* pData, int nSize) {
		if (m_sock == -1)return false;
		return send(m_sock, pData, nSize, 0) > 0;
	}

	//自己打包包以后直接发送包的函数（需要传进来一个打包好的包）
	bool Send(CPacket& pack) {
		TRACE("m_sock=%d\r\n", m_sock);
		if (m_sock == -1)return false;
		return send(m_sock, pack.Data(), pack.Size(), 0) > 0;// pack.nLength+2+4包长度+包头+控制命令+检验和==数据报长度
	}

	//获取想要访问的目录路径的函数
	bool GetFilePath(std::string strPath) {
		if ((m_packet.sCmd >= 2) && (m_packet.sCmd <= 4)) {
			strPath = m_packet.strData;
			return true;
		}
		return false;
	}

	//获取鼠标状态的函数
	bool GetMouseEvent(MOUSEEV& mouse) {
		if (m_packet.sCmd == 5) {
			memcpy(&mouse, m_packet.strData.c_str(), sizeof(MOUSEEV));
			return true;//说明拿到了鼠标状态
		}
		return false;
	}

	// 功能：获取缓存包这个对象本身
	CPacket& GetPacket() {
		return m_packet;
	}

	// 功能：关闭网络连接
	void CloseSock() {
		closesocket(m_sock);
		m_sock = INVALID_SOCKET;
	}

private:
	//将新增类实例所需要的函数定义成私有，那么非类内部代码定义实例就会报错而无法定义成功，这就叫单例。
	std::vector<char> m_buffer;
	SOCKET m_sock;//存放套接字（服务器监听套接字）
	SOCKET m_client;//存放建立好的客户端连接套接字（客户端与服务器进行通信用的套接字，是通信的必要字段）
	CPacket m_packet;//存放数据报，里边会包含客户端与操控端的交互命令、产生的数据等等

	//赋值运算符重载函数，这里是私有成员（结合单例模式，禁止对象赋值，避免多实例）
	CClientSocket& operator-(const CClientSocket& ss) {};

	//拷贝构造函数，同样是私有成员（单例模式下禁止对象拷贝，确保唯一实例）
	CClientSocket(const CClientSocket& ss) {
		m_sock = ss.m_sock;
		m_client = ss.m_client;//初始化
	};

	//确保套接字初始化函数在main函数前被调用
	CClientSocket() {
		m_client = INVALID_SOCKET;//初始化
		if (InitSockEnv() == false) {
			MessageBox(NULL, _T("无法初始化套接字环境，请检查网络设置！"), _T("初始化错误！"), MB_OK | MB_ICONERROR);
			exit(0);//如果套接字环境初始化都错误，程序也没有运行下去的必要了，直接弹出窗口进行报错并退出程序即可。
		}
		m_buffer.resize(BUFFER_SIZE);
	};

	//析构函数，在main函数后被调用
	~CClientSocket() {
		closesocket(m_sock);//在项目结束之前，服务器理应处于工作状态，那么在此之前客户端资源都不应被关闭
		WSACleanup();//由于析构函数的特性，其内部的内容在外部定义的类成员的生命周期内仅会被运行一次
		//与WSAStartup()成对出现，清除网络用
	};

	//初始化网络连接的函数，之后才是获取套接字的操作流程
	BOOL InitSockEnv() {
		WSADATA data;
		if (WSAStartup(MAKEWORD(1, 1), &data) != 0) {
			return false;
		}
		return true;
		//WSAStartup：启动 Winsock 库，MAKEWORD(1,1)指定使用 Winsock 1.1 版本（兼容基础 TCP/IP 功能），&data用于接收初始化结果。
	}

	//用于销毁m_instance套接字资源的静态函数
	static void releaseInstance() {
		if (m_instance != NULL) {
			CClientSocket* tmp = m_instance;
			m_instance = NULL;
			delete tmp;
		}
	}

	static CClientSocket* m_instance;//声明，意味着需要在.cpp文件中定义，否则会报错

	class CHelper {
	public:
		CHelper() {
			CClientSocket::getInstance();
		}
		~CHelper() {
			CClientSocket::releaseInstance();
		}
	};
	static CHelper m_CHelper;
	//他是一个类中类，主要用于实例化时的构造析构调用getInstance、releaseInstance函数，确保套接字资源的初始化与释放
};

/*关于一些知识的思考：
* 可以把 m_sock 想象成 “服务器的电话号码”，所有客户端都通过这个号码打进来（发起连接）。
* m_client 则是 “接通后的通话线路”，每个客户端拨通后会独占一条线路，线路上传递具体的 “对话内容”（数据）。
* 服务器通过 “电话号码”（m_sock）接听电话（accept()），然后用 “通话线路”（m_client）与对方交流。
*
*/


//extern CClientSocket server;
/*
声明外部变量，具体声明是在.cpp文件中，但是直接我们引用时只会引入头文件，
所以需要在头文件中声明在他的.cpp文件中包含一个变量，这样引用他的程序（如main函数）也能使用.cpp文件中定义的变量了
*/









