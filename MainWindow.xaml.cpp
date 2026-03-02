#include "pch.h"
#include "MainWindow.xaml.h"
#if __has_include("MainWindow.g.cpp")
#include "MainWindow.g.cpp"
#endif

#include <microsoft.ui.xaml.window.h>
#include <winrt/Microsoft.UI.Windowing.h>
#include <winrt/Microsoft.UI.Dispatching.h>
#include <Scintilla/Scintilla.h>
#include <lexilla/SciLexer.h>
#include <windows.h>
#include <thread>
#include <atomic>
#include <string>

using namespace winrt;
using namespace Microsoft::UI::Xaml;

// To learn more about WinUI, the WinUI project structure,
// and more about our project templates, see: http://aka.ms/winui-project-info.

namespace winrt::FrostNova::implementation {
	static std::atomic<HWND> g_scintillaHwnd{ nullptr };
	static HWND g_mainWindowHwnd = nullptr;
	static void* (*g_createLexer)(const char*) = nullptr;

	void ApplyLexer(HWND hwnd, const std::wstring& ext) {
		if (!g_createLexer) return;

		if (ext == L".cpp" || ext == L".h") {
			void* pLexer = g_createLexer("cpp");
			SendMessage(hwnd, SCI_SETILEXER, 0, reinterpret_cast<LPARAM>(pLexer));
			SendMessage(hwnd, SCI_SETKEYWORDS, 0, reinterpret_cast<LPARAM>("int void char double float bool for while if else return class struct public private protected namespace using new delete const auto"));

			SendMessage(hwnd, SCI_STYLESETFORE, SCE_C_COMMENT, RGB(0, 128, 0));
			SendMessage(hwnd, SCI_STYLESETFORE, SCE_C_COMMENTLINE, RGB(0, 128, 0));
			SendMessage(hwnd, SCI_STYLESETFORE, SCE_C_NUMBER, RGB(0, 128, 128));
			SendMessage(hwnd, SCI_STYLESETFORE, SCE_C_WORD, RGB(0, 0, 255));
			SendMessage(hwnd, SCI_STYLESETFORE, SCE_C_STRING, RGB(163, 21, 21));
			SendMessage(hwnd, SCI_STYLESETFORE, SCE_C_OPERATOR, RGB(128, 0, 128));
		} else {
			SendMessage(hwnd, SCI_SETILEXER, 0, 0);
			SendMessage(hwnd, SCI_STYLECLEARALL, 0, 0);
		}
	}

	MainWindow::MainWindow() {
		OutputDebugString(L"=================================\n");
		OutputDebugString(L"[MainWindow] Initializing...\n");
		InitializeComponent();

		HMODULE hScintilla = LoadLibrary(L"Scintilla.dll");
		HMODULE hLexilla = LoadLibrary(L"Lexilla.dll");
		if (!hScintilla || !hLexilla) {
			OutputDebugString(L"[FATAL] Failed to Load Dynamic Libraries :(\n");
			return;
		};

		OutputDebugString(L"[MainWindow] Dynamic libraries are loaded.\n");

		g_createLexer = reinterpret_cast<void* (*)(const char*)>(GetProcAddress(hLexilla, "CreateLexer"));

		winrt::com_ptr<IWindowNative> windowNative = this->try_as<::IWindowNative>();
		winrt::check_hresult(windowNative->get_WindowHandle(&g_mainWindowHwnd));

		winrt::Microsoft::UI::Dispatching::DispatcherQueue dispatcherQueue = this->DispatcherQueue();
		std::thread([this, dispatcherQueue]() {
			HWND hwnd = CreateWindowEx(
				0, L"Scintilla", L"",
				WS_POPUP | WS_VISIBLE | WS_CLIPCHILDREN,
				0, 0, 0, 0, g_mainWindowHwnd, nullptr, GetModuleHandle(nullptr), nullptr);

			if (hwnd) {
				SendMessage(hwnd, SCI_SETCODEPAGE, SC_CP_UTF8, 0);
				SendMessage(hwnd, SCI_SETIMEINTERACTION, SC_IME_WINDOWED, 0);

				SendMessage(hwnd, SCI_SETTECHNOLOGY, SC_TECHNOLOGY_DIRECTWRITE, 0);
				SendMessage(hwnd, SCI_STYLESETFONT, STYLE_DEFAULT, reinterpret_cast<LPARAM>("Yu Gothic UI"));
				SendMessage(hwnd, SCI_STYLESETSIZE, STYLE_DEFAULT, 11);
				SendMessage(hwnd, SCI_STYLESETBACK, STYLE_DEFAULT, RGB(249, 249, 249));
				SendMessage(hwnd, SCI_STYLECLEARALL, 0, 0);

				SendMessage(hwnd, SCI_SETMARGINTYPEN, 0, SC_MARGIN_NUMBER);
				SendMessage(hwnd, SCI_SETMARGINWIDTHN, 0, 40);

				SendMessage(hwnd, SCI_STYLESETBACK, STYLE_LINENUMBER, RGB(249, 249, 249));
				SendMessage(hwnd, SCI_STYLESETFORE, STYLE_LINENUMBER, RGB(128, 128, 128));

				ApplyLexer(hwnd, L".cpp");
				SendMessage(hwnd, SCI_SETTEXT, 0, reinterpret_cast<LPARAM>("int main() {\n    // Hello WinUI 3!\n    return 0;\n}"));
			}

			g_scintillaHwnd.store(hwnd);

			dispatcherQueue.TryEnqueue([this]() { ScintillaHost_SizeChanged(nullptr, nullptr); });

			MSG msg;
			while (GetMessage(&msg, nullptr, 0, 0)) {
				TranslateMessage(&msg);
				DispatchMessage(&msg);
			}
		}).detach();

		winrt::Microsoft::UI::WindowId windowId{
			reinterpret_cast<uint64_t>(g_mainWindowHwnd)
		};

		winrt::Microsoft::UI::Windowing::AppWindow appWindow = winrt::Microsoft::UI::Windowing::AppWindow::GetFromWindowId(windowId);
		appWindow.Changed([this](auto&&, auto&& args) {
			if (args.DidPositionChange() || args.DidSizeChange()) {
				ScintillaHost_SizeChanged(nullptr, nullptr);
			}
		});
	}

	void MainWindow::ScintillaHost_SizeChanged(IInspectable const&, SizeChangedEventArgs const&) {
		HWND hwnd = g_scintillaHwnd.load();
		if (hwnd && g_mainWindowHwnd && this->Content() && this->Content().XamlRoot()) {
			winrt::Microsoft::UI::Xaml::Media::GeneralTransform transform = ScintillaHost().TransformToVisual(nullptr);
			winrt::Windows::Foundation::Point point = transform.TransformPoint(winrt::Windows::Foundation::Point{ 0, 0 });
			double scale = this->Content().XamlRoot().RasterizationScale();
			POINT pt{ static_cast<LONG>(point.X * scale), static_cast<LONG>(point.Y * scale) };
			ClientToScreen(g_mainWindowHwnd, &pt);

			int w = static_cast<int>(ScintillaHost().ActualWidth() * scale);
			int h = static_cast<int>(ScintillaHost().ActualHeight() * scale);

			SetWindowPos(hwnd, HWND_TOP, pt.x, pt.y, w, h, SWP_SHOWWINDOW);
		}
	}

	void MainWindow::TabView_SelectionChanged(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::Controls::SelectionChangedEventArgs const& e) {
		OutputDebugString(L"[MainWindow] TabView_SelectionChanged\n");
	}

	void MainWindow::TabView_AddTabButtonClick(winrt::Microsoft::UI::Xaml::Controls::TabView const& sender, winrt::Windows::Foundation::IInspectable const& e) {
		OutputDebugString(L"[MainWindow] TabView_AddTabButtonClick\n");
	}

	void MainWindow::TabView_TabCloseRequested(winrt::Microsoft::UI::Xaml::Controls::TabView const& sender, winrt::Microsoft::UI::Xaml::Controls::TabViewTabCloseRequestedEventArgs const& e) {
		OutputDebugString(L"[MainWindow] TabView_TabCloseRequested\n");
	}

	void MainWindow::SaveButton_Click(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& args) {
		OutputDebugString(L"[MainWindow] SaveButton_Click\n");
	}

	void MainWindow::OpenButton_Click(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& args) {
		OutputDebugString(L"[MainWindow] OpenButton_Click\n");
	}
	
	void MainWindow::LanguageItem_Click(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& args) {
		OutputDebugString(L"[MainWindow] LanguageItem_Click\n");
	}

	void MainWindow::LineEndingItem_Click(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& args) {
		OutputDebugString(L"[MainWindow] LineEndingItem_Click\n");
	}
	
	void MainWindow::EncodingItem_Click(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& args) {
		OutputDebugString(L"[MainWindow] EncodingItem_Click\n");
	}
	

	void MainWindow::UpdateStatusLabel() {
		// StatusButton().Label(m_currentEncoding + L"/" + m_currentLineEnding);
	}
}
