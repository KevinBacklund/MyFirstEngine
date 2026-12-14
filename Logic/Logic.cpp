#include "pch.h"
#include <iostream>

extern "C"
{
	_declspec(dllexport) void codeHotReloadTest()
	{
		std::cout << "TEST1" << std::endl;
	}
}