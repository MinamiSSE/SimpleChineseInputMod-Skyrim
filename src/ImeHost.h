#pragma once

// Hosts the IME on a dedicated STA thread. The game thread is already MTA by
// the time SKSE plugins load, which makes TSF (and TSF-based input methods)
// unavailable there.
class ImeHost final : public Singleton<ImeHost>
{
public:
	void Start(HWND a_gameWindow);
	bool SetActive(bool a_active);

private:
	static constexpr UINT kActivateMessage = WM_APP + 0x510;
	static constexpr UINT_PTR kFocusTimer = 1;
	static constexpr UINT_PTR kSpecialKeyTimer = 2;

	static LRESULT CALLBACK WndProc(HWND a_hWnd, UINT a_uMsg, WPARAM a_wParam, LPARAM a_lParam);

	void ThreadMain(std::promise<void>* a_ready);
	void Activate();
	void Deactivate();
	void SetImeOpen(bool a_open);

	std::atomic<HWND> m_window{ nullptr };
	std::atomic_bool m_active{ false };
	HWND m_gameWindow{};
	bool m_started{ false };
};
