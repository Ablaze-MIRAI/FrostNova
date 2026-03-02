#pragma once

#include "MainWindow.g.h"

namespace winrt::FrostNova::implementation {
	struct MainWindow : MainWindowT<MainWindow> {
		MainWindow();

		void ScintillaHost_SizeChanged(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::SizeChangedEventArgs const& args);
		void SaveButton_Click(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& args);
		void OpenButton_Click(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& args);
		void LanguageItem_Click(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& args);
		void LineEndingItem_Click(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& e);
		void EncodingItem_Click(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& e);
		
	private:
		HWND m_scintillaHwnd{ nullptr };
		winrt::hstring m_currentLineEnding{ L"CRLF" };
		winrt::hstring m_currentEncoding{ L"UTF-8" };
		void UpdateStatusLabel();
	};
}

namespace winrt::FrostNova::factory_implementation {
	struct MainWindow : MainWindowT<MainWindow, implementation::MainWindow> {};
}
