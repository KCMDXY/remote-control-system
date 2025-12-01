// RemoteCtrl.cpp : 此文件包含 "main" 函数。程序执行将在此处开始并结束。

#include "pch.h"
#include "framework.h"
#include "RemoteCtrl.h"
#include "ServerSocket.h"
#include <direct.h> //与磁盘有关的库

#ifdef _DEBUG
#define new DEBUG_NEW
#endif
//以下为配置项，比较简单的方法是进入项目->属性，去配置比较可视化
//#pragma comment( linker, "/subsystem:windows /entry:WinMainCRTStartup" )
//#pragma comment( linker, "/subsystem:windows /entry:mainCRTStartup" )
//#pragma comment( linker, "/subsystem:console /entry:mainCRTStartup" )
//#pragma comment( linker, "/subsystem:console /entry:WinMainCRTStartup" )


// 唯一的应用程序对象
//分支003
//2025.11.26决定，本地子功能开发在sub_func分支进行，local_branch分支用于协作开发与本地版本验证
CWinApp theApp;

using namespace std;
//将字节数据（byte*）转换为十六进制字符串并输出到调试窗口（OutputDebugStringA），用于调试数据传输（如网络数据包）
void Dump(byte* pData, size_t nSize) {
    std::string strOut;
    for (size_t i = 0; i < nSize; i++) {
        char buf[8] = "";
        // 每十六个字节换一行
        if (i > 0 && (i % 16 == 0)) strOut += "\n";
        // 每2个字节为一组，组间加空格（第1个字节后不加，第2个及之后的字节前加）
        if (i > 0 && (i % 1 == 0) ) strOut += " ";
        
        snprintf(buf, sizeof(buf), "%02X", pData[i] & 0xFF);
        strOut += buf;
    }
    strOut += "\n";
    OutputDebugStringA(strOut.c_str());
}

//用于扫描磁盘信息并打包发回
int MakeDriverInfo() { 
    //1=>A  2=>B  3=>C ... 26=>Z;_chdrive函数返回0就代表识别到第几个的盘符，AB盘属于软盘，在8090年代淘汰，但操作系统中仍有他们的痕迹
    std::string result;//记录盘符结果
    for (int i = 1; i <= 26; ++i) {
        if (_chdrive(i) == 0) {
            if (result.size() > 0) {
                result += ',';
            }
            result += 'A' + i - 1;
        }
    }
    CPacket pack(1, (byte*)result.c_str(), result.size());//声明一个包类的实例对扫描结果进行打包
    Dump((byte*)pack.Data(), pack.Size());//把包数据用字节转换函数进行转换并输出
    //CServerSocket::getInstance()->Send(pack);//2025.12.1没有网络，所以发不出去，会报错
    return 0;
}


int main()
{
    int nRetCode = 0;

    HMODULE hModule = ::GetModuleHandle(nullptr);

    if (hModule != nullptr)
    {
        // 初始化 MFC 并在失败时显示错误
        if (!AfxWinInit(hModule, nullptr, ::GetCommandLine(), 0))
        {
            // TODO: 在此处为应用程序的行为编写代码。
            wprintf(L"错误: MFC 初始化失败\n");
            nRetCode = 1;
        }
        else
        {   /*1进度的可控性 2对接的方便性 3可行性评估，提早暴露风险
                TOD0: socket（套接字）、bind（绑定）、listen（监听）、
                  accept（接收）、read（读取）、write（写入）、close（关闭）
            */

            //CServerSocket* pserver = CServerSocket::getInstance();//创建单例
            //int count=0;
            //if (pserver->InitSocket() == false) {
            //    MessageBox(NULL, _T("网络初始化异常，未能成功初始化，请检查网络状态！"), _T("网络初始化失败"), MB_OK | MB_ICONERROR);
            //    exit(0);
            //}
            //while (CServerSocket::getInstance() != nullptr) {
            //    
            //    if (pserver->AcceptClient() == false) {
            //        if (count >= 3) {
            //            MessageBox(NULL, _T("多次无法正常接入用户，结束程序！"), _T("接入用户失败"), MB_OK | MB_ICONERROR);
            //            exit(0);
            //        }
            //        MessageBox(NULL, _T("无法正常接入用户，自动重试！"), _T("接入用户失败"), MB_OK | MB_ICONERROR);
            //        count++;
            //    }
            //    int ret = pserver->DealCommand();
            //}  
            
            //sub_func分支特有，在子功能分支中可以屏蔽一些代码，专心一些功能的开发，后期再合并到master分支中进行测试
            MakeDriverInfo();//调用

//套接字初始化
/*
{
    CServerSocket server;//套接字服务类的对象，声明以后自动调用构造、析构函数，套接字再次初始化，会造成错误
}
    //CServerSocket类的本意是我自己创建一个类对网络初始化的代码进行封装，在main函数中可以做到调用仅一次；
    //但是如果有人也在main函数中创建一个CServerSocket的对象，那么构造函数析构函数会再次被调用，造成错误
    //为了防止这种错误，我们需要引入“单例”的概念，
*/

/*注意：以下WSAStartup与WSAScleanup的服务器建立过程并不能直接使用，他是一个思路，
但是每当我们进行面向对象的开发时，构建服务器之前都要有一套这样的考虑流程。
那么服务器建立的这个流程，我们的希望则是他在程序第一次运行时也进行运行，在程序结束时也进行1次终止且全过程仅运行一次，
那么静态全局变量就符合我们的要求了，我们可以将这个需求封装成一个静态全局变量的模块，然后调用即可。
*/
/*
            //WSADATA data;
            //WSAStartup(MAKEWORD(1, 1), &data);
            //WSAStartup：启动 Winsock 库，MAKEWORD(1,1)指定使用 Winsock 1.1 版本（兼容基础 TCP/IP 功能），&data用于接收初始化结果。
            SOCKET serv_sock = socket(PF_INET, SOCK_STREAM, 0);
            //PF_INET：使用 IPv4 地址族; SOCK_STREAM 为TCP协议，可靠传输适合当前项目
            //TPDO:校验
            sockaddr_in  serv_adr , client_adr;//创建一个IPV4地址族的变量
            memset(&serv_adr, 0, sizeof(serv_adr));//使用前将地址全部初始化为0防止干扰
            serv_adr.sin_family = AF_INET;//指定地址族为 IPv4（与PF_INET对应）
            serv_adr.sin_addr.s_addr = INADDR_ANY;//绑定到当前主机的所有可用 IP 地址（服务端通常用这个值，接收任意 IP 的客户端连接）
            serv_adr.sin_port = htons(9527);
            //绑定
            bind(serv_sock, (sockaddr*)&serv_adr, sizeof(serv_adr));//强制数据类型转换
            //TODO:
            listen(serv_sock, 1);//监听端一般只有一个人，也就是控制方不会有很多人
            char buffer[1024];
            int cli_sz = sizeof(client_adr);
            //SOCKET client = accept(serv_sock,(sockaddr*)&client_adr,&cli_sz);
            //recv(client, buffer, sizeof(buffer), 0);
            //send(client, buffer, sizeof(buffer), 0);
            closesocket(serv_sock);
            //WSACleanup();//与WSAStartup()成对出现，清除网络用

            //全局静态变量：在程序运行之前就会进行初始化，在main函数返回后才会进行析构，可以满足我们对服务器建立与断连的要求。
*/



        }
    }
    else
    {
        // TODO: 更改错误代码以符合需要
        wprintf(L"错误: GetModuleHandle 失败\n");
        nRetCode = 1;
    }

    return nRetCode;
}
