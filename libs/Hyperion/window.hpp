#pragma once

//win32 include

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <windows.h>
#include <windowsx.h>

static HWND window;

#endif

//normal includes

#include <string>
#include <vector>

#include "renderer.hpp"
#include "renderer_classes.hpp"

#include <iostream>
#include "framebuffer.hpp"
#include "button_manager.hpp"

#include "file_handler.hpp"
#include "font_interpreter.hpp"

#include "input_dispatcher.hpp"

static InputDispatcher inputDispatcher;

#include <fstream>
#include <cmath>

// global vars

static bool running = true;

FrameBuffer Buffer {};

// (global) code stuff



// functions			

inline void quitApp()
{
	running = false;
}

LRESULT CALLBACK windows_window_callback(HWND window, UINT msg,
										 WPARAM wParam, LPARAM lParam)
{
	LRESULT result = 0;
	switch(msg)
	{
		case WM_SIZE:
		{
			int width = LOWORD(lParam);
			int height = HIWORD(lParam);

			if (width == 0 || height == 0)
			{
				break;
			}
			
			if (!Buffer.memory)
			{
				break;
			}
			else
			{
				Buffer = reAllocFrameBuffer(width*height*sizeof(uint32_t),width,height);
				updateRenderDimensions(width,height);
			} 

			if (!Buffer.memory)
			{
				quitApp();
				break;
			}

			break;
		}

		case WM_CREATE:
		{
			break;
		}

		case WM_CLOSE:
		{
			running = false;
			break;
		}

		case WM_LBUTTONDOWN:
		{
			int cursorx = GET_X_LPARAM(lParam);
            int cursory = GET_Y_LPARAM(lParam);

			std::cout << "LeftClicked on: " << cursorx << "," << cursory << std::endl;

			if (clickButtonAt(cursorx, cursory))
			{
				returnFrame();
			}
			else
			{
				inputDispatcher.loop_over(MouseButton::Left,MouseButtonState::MouseButtonDown);
			}

    		break;
		}

		case WM_RBUTTONDOWN:
		{
			int cursorx = GET_X_LPARAM(lParam);
            int cursory = GET_Y_LPARAM(lParam);

			std::cout << "RightClicked on: " << cursorx << "," << cursory << std::endl;

			inputDispatcher.loop_over(MouseButton::Right,MouseButtonState::MouseButtonDown);
			break;
		}

		case WM_KEYDOWN:
		{
			inputDispatcher.loop_over(wParam,KeyState::KeyDown);
			break;
		}

		case WM_PAINT:
		{ 
			PAINTSTRUCT ps; 

			BeginPaint(window, &ps); 
			EndPaint(window, &ps); 

			frameChanged = true; 
			break;
		}

		default:
		{
			// windows default input
			result = DefWindowProcA(window,msg,wParam,lParam);
		}
	}
	return result;
}
inline bool platform_create_window(int width, int height, const char* title)
{
	HINSTANCE instance = GetModuleHandleA(0);

	WNDCLASSA wc = {};
	wc.hInstance = instance;
	wc.hIcon = (HICON)LoadImage(instance,"icon.ico",IMAGE_ICON,32,29,LR_LOADFROMFILE);
	wc.hCursor = LoadCursor(NULL,IDC_ARROW); // default twin
	wc.lpszClassName = title; // not the title
	wc.lpfnWndProc = windows_window_callback;

	if (!RegisterClassA(&wc))
	{
		return false;
	}

	// WS_CAPTION | WS_SYSMENU | WS_THICKFRAME | WS_MINIMIZEBOX | WS_MAXIMIZEBOX
	int dwStyle = WS_OVERLAPPEDWINDOW;

	window = CreateWindowExA(0, title, // reference lpszClassName
								  title, // real title
								  dwStyle,
								  100, //position x
								  100, // position y
								  width,
								  height,
								  NULL, //parent
								  NULL, // MENU
								  instance,
								  NULL); // lpParam

	if(window == NULL)
	{
		return false;
	}

	ShowWindow(window,SW_SHOW);

	return true;
}

inline void platform_update_window()
{
	MSG msg;

	while(PeekMessageA(&msg, nullptr,0,0,PM_REMOVE))
	{
		TranslateMessage(&msg);
		DispatchMessageA(&msg);
	}
}

inline void displayBuffer(HWND window, FrameBuffer fa)
{
	HDC subwindow = GetDC(window);
	RECT rect;
	GetClientRect(window, &rect);

	int width = rect.right - rect.left;
	int height = rect.bottom - rect.top;

	BITMAPINFO bitmapInfo{};

	bitmapInfo.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
	bitmapInfo.bmiHeader.biWidth = width;
	bitmapInfo.bmiHeader.biHeight = -height;
	bitmapInfo.bmiHeader.biPlanes = 1;
	bitmapInfo.bmiHeader.biBitCount = 32;
	bitmapInfo.bmiHeader.biCompression = BI_RGB;

	SetDIBitsToDevice(subwindow, // reference to hdc
					  0, 
					  0,
					  width,
					  height,
					  0,
				 	  0,
					  0,
					  height,
					  fa.memory, //reference to the allocated memory
					  &bitmapInfo, //info on reading the allocated memory (see line 8 through 15 of the function)
					  DIB_RGB_COLORS //color usage
	);
	
	ReleaseDC(window, subwindow);

	std::cout << "Frame Rendered" <<std::endl;
}

inline void initialise_window(int x, int y)
{
    platform_create_window(x,y,"Iapetus");

	// FrameBuffer setup

	Buffer = createFrameBuffer(x*y*sizeof(uint32_t),x,y);
	
	if (!Buffer.memory)
	{
		// check if the creation failed
		quitApp();
	}

	// keybind setup

	inputDispatcher.Connect(InputEvent{KeyEvent{Key::C,KeyState::KeyDown},changeTriangleColor});
	inputDispatcher.Connect(InputEvent{KeyEvent{Key::Shift,KeyState::KeyDown},returnFrame});

	// main update loop

	LARGE_INTEGER freq;
	QueryPerformanceFrequency(&freq);

	createTriangle(Vector3(-3,-2,6), Vector3(3,-2,6), Vector3(-3,4,6), Color3(255,0,0));
	addTriangle(Vector3(3,-2,6), Vector3(3,4,6), Vector3(-3,4,6), Color3(0,255,0));

	while(running)
	{
		if (!frameChanged) WaitMessage(); 

		platform_update_window();

		if(frameChanged)
		{
			LARGE_INTEGER a, b;
			QueryPerformanceCounter(&a);

			clearFrameBuffer();

			RECT rect;
			GetClientRect(window, &rect);

			int width  = rect.right - rect.left;
			int height = rect.bottom - rect.top;

			updateRenderDimensions(width, height);
			updateFrameBufferDimensions(width, height);

			renderloop();

			displayBuffer(window, Buffer);

			QueryPerformanceCounter(&b);

			double ticks = static_cast<double>(b.QuadPart - a.QuadPart);

			char title[96];
			std::snprintf(title, sizeof(title), "Iapetus - %.0f ticks (%.0f Hz) - %.0f FPS", ticks, static_cast<double>(freq.QuadPart),static_cast<double>(freq.QuadPart)/ticks);
			SetWindowTextA(window, title);

			frameChanged = false;
		}
	}

	std::free(Buffer.memory);
	RESET_FILEBUFFER();
}