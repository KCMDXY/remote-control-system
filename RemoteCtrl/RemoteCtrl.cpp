// RemoteCtrl.cpp : 此文件包含 "main" 函数。程序执行将在此处开始并结束。

#include "pch.h"
#include "framework.h"
#include "RemoteCtrl.h"
#include "ServerSocket.h"
#include <direct.h> //与磁盘有关的库
#include <atlimage.h>//图形库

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


#include<list>
#include<io.h> //里边有_findfirst函数
//存放文件信息的结构体
typedef struct file_info {
    //结构体也可有构造函数
    file_info() {
        IsInvalid = 0;
        IsDirectory = -1;
        HasNext = 0;//默认没文件
        memset(szFileName, 0, sizeof(szFileName));//清空文件名
    }
    bool IsInvalid = 0;//是否有效
    bool IsDirectory;//是否为目录，0否、1是
    bool HasNext;//是否还有后续，0无、1有（这里的后续是指路径下文件夹下面是否还有文件，为了查到一个文件就返回一个，而不是等着查了很多一直卡着不返回）
    char szFileName[256];//存放文件名
}FILEINFO,*PFILEINFO;
//用于查看指定目录下的文件信息
int MakeDirectoryInfo() {
    std::string strPath;
    std::list<FILEINFO>listFileInfos;
    if (CServerSocket::getInstance()->GetFilePath(strPath) == false) {//只有当sCmd==2时，他才返回true与对应的路径信息
        OutputDebugString(_T("当前的命令，不是获取文件列表，命令解析错误！！！"));
        return -1;
    }
    if (_chdir(strPath.c_str()) != 0) { //int _chdir(const char *dirname)函数的作用：切换当前工作目录到 dirname 指定的路径。
        /*返回 0：表示成功切换到目标目录（说明对该目录有访问权限）。
        返回 -1：表示切换失败（失败原因包括 “没有权限访问目录”“目录不存在” 等）。*/
        FILEINFO finfo;
        finfo.IsInvalid = true;
        finfo.IsDirectory = true;
        finfo.HasNext = false;//没有权限访问文件夹，那肯定没有下1个文件了
        memcpy(finfo.szFileName, strPath.c_str(), strPath.size());
        //listFileInfos.push_back(finfo);
        CPacket pack(2, (byte*)&finfo, sizeof(finfo));//打包文件信息
        CServerSocket::getInstance()->Send(pack);//发送文件信息
        OutputDebugString(_T("没有权限访问目录！！！"));
        return -2;
    }
    _finddata_t fdata;
    int hfind = 0;
    if ((hfind = _findfirst("*", &fdata)) == -1) { //说明给定的路径里没有任何文件
        OutputDebugString(_T("没有找到任何文件！！！"));
        return -3;
    }
    do {
        FILEINFO finfo;
        finfo.IsDirectory = (fdata.attrib & _A_SUBDIR) != 0;//与&上一个属性，如果返回0则表示这个路径不是一个文件夹，如果是0则表示是一个文件夹
        memcpy(finfo.szFileName, fdata.name, strlen(fdata.name));
        //listFileInfos.push_back(finfo); 
        CPacket pack(2, (byte*)&finfo, sizeof(finfo));//打包文件信息
        CServerSocket::getInstance()->Send(pack);//发送文件信息的包   
    } while (!_findnext(hfind, &fdata));
    //注意，一有信息就发送好一点，因为有的文件夹有海量的文件，你不能说等着查完所有文件才发送返回信息，这样对于使用是很不友好的，
    //控制端与客户端会产生很大的延迟，即便是TCP连接，也不能一直占用资源而不做任何事，很浪费。
    //发送信息到控制端
    FILEINFO finfo;
    finfo.HasNext = false;//此时finfo.HasNext置空，然后这个信息被打包进下一个包发给控制端
    CPacket pack(2, (byte*)&finfo, sizeof(finfo));//打包文件信息（finfo.HasNext为false表示文件数据已发送完毕，这样控制端就不会一直等待文件信息的发送了）
    CServerSocket::getInstance()->Send(pack);//发送文件信息的包  
    return 0;
}


//打开文件的函数（核心操作为调用“双击文件”的函数）
int RunFile() {
    std::string strPath;
    CServerSocket::getInstance()->GetFilePath(strPath);
    ShellExecuteA(NULL, NULL, strPath.c_str(), NULL, NULL, SW_SHOWNORMAL);//相当于双击了一下文件图标
    CPacket pack(3, NULL, 0);//打包文件信息
    CServerSocket::getInstance()->Send(pack);//发送文件信息
    return 0;
}
//功能：下载文件并通过网络发送给客户端
int DownloadFile() {
    std::string strPath; // 存储要下载的文件路径
    long long data = 0;
    CServerSocket::getInstance()->GetFilePath(strPath); // 从服务器单例中获取目标文件的路径（具体路径由之前的命令交互确定）
    FILE* pFile = NULL;
    errno_t err = fopen_s(&pFile , strPath.c_str(), "rb");// 以二进制只读方式打开文件（"rb"确保跨平台兼容性，避免文本模式转换）
    if (err != 0) 
    {   // 发送一个空包（命令4；此时data默认为0，表示是一个空包）告知客户端文件打开失败
        CPacket pack(4, (byte*)&data, 0);
        CServerSocket::getInstance()->Send(pack);
        return -1; 
    }

    if (pFile != NULL) {
        fseek(pFile, 0, SEEK_END);//将文件指针移动到文件末尾（SEEK_END 表示文件结尾）
        data = _ftelli64(pFile);//_ftelli64 支持大文件（超过4GB）----ftell系列函数支持获取当前文件指针的位置，用于获取文件大小
        CPacket head(4, (byte*)&data, 8);//先用8个字节对文件的大小信息进行打包并发送，告对方你点开的文件有多大
        fseek(pFile, 0, SEEK_SET);

        char buffer[1024] = "";  // 缓冲区，每次读取1024字节。  比较慢，所以前面才先写了个文件大小包去发送，防止控制方等得久不耐烦。
        size_t rlen = 0;
        /*循环读取文件内容并发送：
            1. 每次最多读取1024字节到buffer
            2. 将读取的内容打包（命令4）并发送给客户端
            3. 当实际读取字节数小于1024时，说明已到文件末尾，退出循环
         */
        do {
            rlen = fread(buffer, 1, 1024, pFile);  // 读取文件数据到缓冲区 (fread函数为读取二进制文件内容的函数)
            CPacket pack(4, (BYTE*)buffer, rlen);
            CServerSocket::getInstance()->Send(pack);
        } while (rlen >= 1024);  // 若读取满1024字节，继续循环；否则结束
        
        fclose(pFile);  // 这句话一定要写，开启文件后一定要关闭，释放资源。
    }
    // 发送一个空包（命令4）作为文件传输结束的标志 。虽然已经知道文件大小了，但防止读一半不能读了所以添加一个终止符也是可以的。
    CPacket pack(4, NULL, 0);
    CServerSocket::getInstance()->Send(pack);
    return 0;
}
/*fopen_s的设计更安全：
 *  它的返回值是错误码（而非文件指针），调用成功返回0，失败返回非 0；
 *  文件指针通过 ** 输出参数（&pFile）** 传递，避免了 “返回NULL未校验” 的风险
 */


//鼠标操作函数
int MouseEvent() {
    MOUSEEV mouse;
    if (CServerSocket::getInstance()->GetMouseEvent(mouse)) {
        DWORD nFlags = 0;
        switch (mouse.nButton) {
            case 0://左键
                nFlags = 1;
                break;
            case 1://右键
                nFlags = 2;
                break;
            case 2://中键
                nFlags = 4;
                break;
            case 4://鼠标移动
                nFlags = 8;
                break;
        }
        if (nFlags != 8)SetCursorPos(mouse.ptXY.x, mouse.ptXY.y);//设置鼠标的位置（控制端对客户端的操作）
        switch (mouse.nAction) {
            case 0://单击
                nFlags = 1;
                break;
            case 1://双击
                nFlags = 2;
                break;
            case 2://按下
                nFlags = 4;
                break;
            case 3://放开
                break;
            default://单纯的鼠标移动，不做任何操作
                break;
        }
        switch (nFlags){
            case 0x21: // 左键双击 //没有break，会向下渗透，执行两次单击操作
                mouse_event(MOUSEEVENTF_LEFTDOWN, 0, 0, 0, GetMessageExtraInfo());
                mouse_event(MOUSEEVENTF_LEFTUP, 0, 0, 0, GetMessageExtraInfo());
            case 0x11: // 左键单击
                mouse_event(MOUSEEVENTF_LEFTDOWN, 0, 0, 0, GetMessageExtraInfo());
                mouse_event(MOUSEEVENTF_LEFTUP, 0, 0, 0, GetMessageExtraInfo());
                break;
            case 0x41: // 左键按下
                mouse_event(MOUSEEVENTF_LEFTDOWN, 0, 0, 0, GetMessageExtraInfo());
                break;
            case 0x81: // 左键放开
                mouse_event(MOUSEEVENTF_LEFTUP, 0, 0, 0, GetMessageExtraInfo());
                break;

            case 0x22: // 右键双击
                mouse_event(MOUSEEVENTF_RIGHTDOWN, 0, 0, 0, GetMessageExtraInfo());
                mouse_event(MOUSEEVENTF_RIGHTUP, 0, 0, 0, GetMessageExtraInfo());
            case 0x12: // 右键单击
                mouse_event(MOUSEEVENTF_RIGHTDOWN, 0, 0, 0, GetMessageExtraInfo());
                mouse_event(MOUSEEVENTF_RIGHTUP, 0, 0, 0, GetMessageExtraInfo());
                break;
            case 0x42: // 右键按下
                mouse_event(MOUSEEVENTF_RIGHTDOWN, 0, 0, 0, GetMessageExtraInfo());
                break;
            case 0x82: // 右键放开
                mouse_event(MOUSEEVENTF_RIGHTUP, 0, 0, 0, GetMessageExtraInfo());
                break;

            case 0x24: // 中键双击
                mouse_event(MOUSEEVENTF_MIDDLEDOWN, 0, 0, 0, GetMessageExtraInfo());
                mouse_event(MOUSEEVENTF_MIDDLEUP, 0, 0, 0, GetMessageExtraInfo());
            case 0x14: // 中键单击
                mouse_event(MOUSEEVENTF_MIDDLEDOWN, 0, 0, 0, GetMessageExtraInfo());
                mouse_event(MOUSEEVENTF_MIDDLEUP, 0, 0, 0, GetMessageExtraInfo());
                break;
            case 0x44: // 中键按下
                mouse_event(MOUSEEVENTF_MIDDLEDOWN, 0, 0, 0, GetMessageExtraInfo());
                break;
            case 0x84: // 中键放开
                mouse_event(MOUSEEVENTF_MIDDLEUP, 0, 0, 0, GetMessageExtraInfo());
                break;
            case 0x08: // 单纯的鼠标移动
                mouse_event(MOUSEEVENTF_MOVE, mouse.ptXY.x, mouse.ptXY.y, 0, GetMessageExtraInfo());
                break;

            default:
                break;
        }
        CPacket pack(4, NULL, 0);
        CServerSocket::getInstance()->Send(pack);
    }
    else {
        OutputDebugString(_T("获取鼠标操作参数失败！！！"));
        return -1;
    }
    return 0;
}


// 引入GDI+头文件
#include <gdiplus.h>
// 链接GDI+库
#pragma comment(lib, "gdiplus.lib")
//功能：实现屏幕截图，并将截图以PNG格式（测试多个类型后进行取舍的）打包发送给客户端
int SendScreen() {
    //GDI图像容器，是MFC的CImage对象，用于存储截图
    CImage screen;
    //获取整个屏幕的上下文（DC），参数为NULL表示获取的是整个屏幕的DC，用于后续绘制/截图操作
    HDC hScreen = ::GetDC(NULL);

    //获取屏幕参数
    //1.获取屏幕的颜色位数（每像素的位数），GetDeviceCaps函数传进去屏幕DC与“请求每像素颜色位数”
    int nBitPerPixel = GetDeviceCaps(hScreen, BITSPIXEL);
    //2.屏幕宽度（水平分辨率）
    int nWidth = GetDeviceCaps(hScreen, HORZRES);
    //3.屏幕高度（垂直分辨率）
    int nHeight = GetDeviceCaps(hScreen, VERTRES);

    //创建于屏幕尺寸、颜色位数匹配的CImage（准备存储截图）
    screen.Create(nWidth, nHeight, nBitPerPixel);
    //将屏幕内容复制到CImage的DC中：
    //参数：目标DC（截图容器）、目标起点（0,0）、目标宽高（1920,1024）、源DC（屏幕）、元起点（0,0）、复制方式
    BitBlt(screen.GetDC(), 0, 0, nWidth, nHeight, hScreen, 0, 0, SRCCOPY);
    ReleaseDC(NULL, hScreen);//释放屏幕DC，与GetDC成对调用，避免资源浪费
    
    //将CImage存储到内存流再打包发送
    //1.分配可以移动的全局内存块（用于存储PNG数据）
    HGLOBAL hMem = GlobalAlloc(GMEM_MOVEABLE, 0);
    if (hMem == NULL)return -1;

    IStream* pStream = NULL;//2.在全局内存上创建IStream
    HRESULT ret = CreateStreamOnHGlobal(hMem, true, &pStream);
    if (ret == S_OK) {
        //3.将CImage以PNG的格式保存到内存流
        screen.Save(pStream, Gdiplus::ImageFormatPNG);
        //4.将内存流指针移回起始位置，准备读取数据
        LARGE_INTEGER bg = { 0 };
        pStream->Seek(bg, STREAM_SEEK_SET, NULL);
        //5.锁定全局内存，获取PNG数据的指针和大小
        PBYTE pData = (LPBYTE)GlobalLock(hMem);
        SIZE_T nSize = GlobalSize(hMem);
        //6.打包数据并发送
        CPacket pack(6, pData, nSize);
        CServerSocket::getInstance()->Send(pack);
        //7.解锁全局内存，与GlobalLock成对调用
        GlobalUnlock(hMem);
    }
    // （注释代码）测试PNG/JPG格式的保存耗时
    /*
    for (int i = 0; i < 10; i++) {
        DWORD tick = GetTickCount64();//获取从系统启动到当前时刻所经过的毫秒数（以 64 位整数返回）
        screen.Save(_T("test2025.png"), Gdiplus::ImageFormatPNG);//保存到硬盘
        TRACE("png %d\r\n", GetTickCount64() - tick); // 打印PNG保存耗时
        tick = GetTickCount64();
        screen.Save(_T("test2025.jpg"), Gdiplus::ImageFormatJPEG);
        TRACE("jpg %d\r\n", GetTickCount64() - tick); // 打印JPG保存耗时
    }
    */
    pStream->Release();//释放内存流
    GlobalFree(hMem);  //释放全局内存
    screen.ReleaseDC();//释放CImage的DC
    return 0;
}/*
 位图表示色彩时：红绿蓝三种颜色表示他们的颜色深度用0--255来表示，数值越大颜色愈深（0为黑，三个255为透明）
 255在二进制中是8位数字来表示的，所以位图颜色nBitPerPixel获取到的值应为8+8+8=24，也就是说位图颜色一般是24位每像素。
 一个1920*1080的屏幕大小一般为1920*1080*24=49,766,400。
 */


#include"LockDialog.h"
CLockDialog dlg;//全局变量，对话框资源
unsigned threadid = 0;//存储进程ID用

//子线程用于实现锁机窗口，防止锁机以后无法开机的线程问题，因为点击键盘的消息队列只在锁机函数里时，其他函数无法对他进行干扰导致锁死
unsigned _stdcall threadLockDlg(void* arg) 
{
    TRACE("%s(&d):%d\r\n", __FUNCTION__, __LINE__, GetCurrentThreadId());

    dlg.Create(IDD_DIALOG_INFO, NULL);//创建对话框：IDD_DIALOG_INFO是对话框的资源ID（在资源文件中定义），NULL表示无父窗口
    dlg.ShowWindow(SW_SHOW);//显示对话框：SW_SHOW表示正常显示窗口（与SW_HIDE隐藏相对）
    //遮蔽后台窗口
    CRect rect;
    rect.left = 0;
    rect.top = 0;
    rect.right = GetSystemMetrics(SM_CXFULLSCREEN);
    rect.bottom = GetSystemMetrics(SM_CYFULLSCREEN);
    rect.bottom *= 1.05;
    TRACE("right = %d bottom = %d\r\n", rect.right, rect.bottom);
    dlg.MoveWindow(rect);
    //设置对话框为置顶窗口（关键锁定逻辑）
    dlg.SetWindowPos(&dlg.wndTopMost, 0, 0, 0, 0, SWP_NOSIZE | SWP_NOMOVE);
    //&dlg.wndTopMost：指定窗口置顶（始终在所有窗口最上层）;后四个0：x、y坐标和宽高，因后续参数SWP_NOSIZE|SWP_NOMOVE，此处无效; SWP_NOSIZE：保持窗口原有大小，不改变; SWP_NOMOVE：保持窗口原有位置，不移动。

    //限制鼠标功能：禁止点击产生的反馈，虽然还是能点但没用
    ShowCursor(false);
    ::ShowWindow(::FindWindow(_T("Shell_TrayWnd"), NULL), SW_HIDE);//隐藏系统任务栏并让窗口置于顶层

    //dlg.GetWindowRect(rect);
    rect.left = 0;
    rect.top = 0;
    rect.right = 1;
    rect.bottom = 1;
    ClipCursor(rect);//限制鼠标活动范围:严格为屏幕左上角不能动

    MSG msg;  // 存储系统消息的结构体（如键盘、鼠标事件）
    //启动消息循环（保证窗口能响应事件，如显示、键盘输入）
    //    GetMessage：从消息队列中获取消息，无消息时阻塞，有消息时返回非0
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);  // 翻译消息（如将WM_KEYDOWN转换为WM_CHAR，处理字符输入）
        DispatchMessage(&msg);   // 分发消息到对应的窗口过程（让对话框响应消息）
        //监听键盘按下事件（WM_KEYDOWN）
        if (msg.message == WM_KEYDOWN) {
            // 打印消息详情（调试用）：消息类型、按键虚拟键码、附加参数
            TRACE("msg:%08X wparam:%08X lparam:%08X\r\n", msg.message, msg.wParam, msg.lParam);
            // 判断是否按下ESC键：0x1B是ESC键的虚拟键码
            if (msg.wParam == 0x1B) {
                break;  // 按下ESC，跳出消息循环，解除锁定
            }
        }
    }

    ShowCursor(true);
    ::ShowWindow(::FindWindow(_T("Shell_TrayWnd"), NULL), SW_SHOW);//恢复隐藏的系统任务栏
    dlg.DestroyWindow();//销毁对话框（与Create成对调用）
    _endthreadex(0);//关闭子线程
    return 0;
}

// 功能：创建一个置顶对话框实现简易界面锁定，按下ESC键解锁
int LockMachine(){
    if ((dlg.m_hWnd == NULL) || (dlg.m_hWnd == INVALID_HANDLE_VALUE)) {
        //_beginthread(threadLockDlg, 0, NULL);//启动锁机子线程，控制屏幕显示、鼠标、键盘
        _beginthreadex(NULL,0, threadLockDlg, 0, NULL,&threadid);
        TRACE("threadid=%d\r\n", threadid);
    }
    CPacket pack(7, NULL, 0);
    CServerSocket::getInstance()->Send(pack);
    return 0; 
}
// 功能：将锁机界面关闭并退出锁机状态，具体为向对应锁机线程发送信息进行关闭
int UnLockMachine() {
    //dlg.SendMessage(WM_KEYDOWN, 0x1B, 00010001);//模拟atlTraceGeneral - msg:00000100 wparam:0000001B lparam:00010001。模拟按下退出键的操作。
    //::SendMessage(dlg.m_hWnd, WM_KEYDOWN, 0x1B, 0x01E0001);
    PostThreadMessage(threadid, WM_KEYDOWN, 0x1B, 0);//向指定线程发送开机按键信息
    CPacket pack(8, NULL, 0);
    CServerSocket::getInstance()->Send(pack);
    return 0;
}


// 功能：测试双端网络连接，仅用于开发人员测试用
int TestConnect() {
    CPacket pack(1981, NULL, 0);
    bool ret = CServerSocket::getInstance()->Send(pack);
    TRACE("Send ret = %d\r\n", ret);
    return 0;
}

// 功能： 处理控制端命令
int ExcuteCommand(int nCmd) {
    int ret = 0;
    switch (nCmd) {
    case 1://查看磁盘分区
        ret=MakeDriverInfo();//调用磁盘分区信息查询函数
        break;
    case 2://查看指定目录下的文件
        ret=MakeDirectoryInfo();
        break;
    case 3: //打开文件
        ret=RunFile();
        break;
    case 4: //下载文件
        ret=DownloadFile();
        break;
    case 5://鼠标操作事件
        ret=MouseEvent();
        break;
    case 6://发送屏幕内容=>发送屏幕的截图
        ret=SendScreen();
        break;
    case 7://锁机
        ret=LockMachine();
        break;
    case 8://解锁
        ret=UnLockMachine();
        break;
    case 1981://测试双端网络连通性
        ret = TestConnect();
        break;

    }
    return ret;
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
            CServerSocket* pserver = CServerSocket::getInstance();//创建单例
            int count=0;
            if (pserver->InitSocket() == false) {
                MessageBox(NULL, _T("网络初始化异常，未能成功初始化，请检查网络状态！"), _T("网络初始化失败"), MB_OK | MB_ICONERROR);
                exit(0);
            }
            while (CServerSocket::getInstance() != nullptr) {
                
                if (pserver->AcceptClient() == false) {
                    if (count >= 3) {
                        MessageBox(NULL, _T("多次无法正常接入用户，结束程序！"), _T("接入用户失败"), MB_OK | MB_ICONERROR);
                        exit(0);
                    }
                    MessageBox(NULL, _T("无法正常接入用户，自动重试！"), _T("接入用户失败"), MB_OK | MB_ICONERROR);
                    count++;
                }
                TRACE("AcceptClient return true\r\n");//接入成功打印成功，方便调试
                int ret = pserver->DealCommand();//获取命令,DealCommand函数获取的是一个文本数据（1、2、3...）
                TRACE("DealCommand ret = %d\r\n", ret);
                if (ret > 0) {
                    ret = ExcuteCommand(pserver->GetPacket().sCmd);//调用控制命令函数
                    TRACE("final server ret = %d\r\n", ret);
                    if (ret != 0) {
                        TRACE("执行命令失败：%d ret=%d\r\n", pserver->GetPacket().sCmd, ret);
                    }
                    pserver->CloseClient();
                    TRACE("success close connect\r\n");
                }
                
            }  
            
            //sub_func分支特有，在子功能分支中可以屏蔽一些代码，专心一些功能的开发，后期再合并到master分支中进行测试
            //int nCmd = 7;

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
