#pragma once

#include "pch.h"
#include "framework.h"


class CServerSocket
{
public:
	CServerSocket() {};
	~CServerSocket() {};

};

extern CServerSocket server;
/*
声明外部变量，具体声明是在.cpp文件中，但是直接我们引用时只会引入头文件，
所以需要在头文件中声明在他的.cpp文件中包含一个变量，这样引用他的程序也能使用.cpp文件中定义的变量了
*/

