#include "PCH.h"

#include "ImeHost.h"

#include "Cirero.h"
#include "InputPanel.h"
#include "Utils.h"

namespace
{
	constexpr wchar_t kHostWindowClass[] = L"SimpleChineseInput.ImeHost";
	constexpr wchar_t kHostWindowTitle[] = L"SimpleChineseInput IME Host";

	void ClearImePreview()
	{
		auto* pIMEPanel = IMEPanel::GetSingleton();
		pIMEPanel->csImeInformation.Enter();
		pIMEPanel->vwsCandidateList.clear();
		pIMEPanel->wstrComposition.clear();
		pIMEPanel->csImeInformation.Leave();
	}
}

void ImeHost::Start(HWND a_gameWindow)
{
	if (m_started) {
		return;
	}

	m_started = true;
	m_gameWindow = a_gameWindow;

	auto ready = std::make_shared<std::promise<void>>();
	auto future = ready->get_future();
	std::thread([this, ready]() {
		ThreadMain(ready.get());
	}).detach();

	if (future.wait_for(std::chrono::seconds(5)) == std::future_status::timeout) {
		WARN("[ImeHost] Timed out waiting for the IME host thread.");
	}
}

bool ImeHost::SetActive(bool a_active)
{
	const HWND hWnd = m_window.load();
	if (!hWnd) {
		return false;
	}
	return PostMessageW(hWnd, kActivateMessage, a_active ? TRUE : FALSE, 0) != FALSE;
}

void ImeHost::ThreadMain(std::promise<void>* a_ready)
{
	WNDCLASSEXW windowClass{};
	windowClass.cbSize = sizeof(windowClass);
	windowClass.lpfnWndProc = WndProc;
	windowClass.hInstance = GetModuleHandleW(nullptr);
	windowClass.lpszClassName = kHostWindowClass;
	if (!RegisterClassExW(&windowClass) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) {
		WARN("[ImeHost] Failed to register window class: {}.", GetLastError());
		a_ready->set_value();
		return;
	}

	const HWND hWnd = CreateWindowExW(
		0,
		kHostWindowClass,
		kHostWindowTitle,
		WS_CHILD,
		0,
		0,
		1,
		1,
		m_gameWindow,
		nullptr,
		windowClass.hInstance,
		nullptr);
	if (!hWnd) {
		WARN("[ImeHost] Failed to create window: {}.", GetLastError());
		a_ready->set_value();
		return;
	}

	ImmAssociateContextEx(hWnd, nullptr, IACE_DEFAULT);
	Cicero::GetSingleton()->SetupSinks();

	m_window.store(hWnd);
	a_ready->set_value();
	INFO("[ImeHost] IME host installed on HWND 0x{:X}.", reinterpret_cast<std::uintptr_t>(hWnd));

	MSG msg{};
	while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
		TranslateMessage(&msg);
		DispatchMessageW(&msg);
	}

	Cicero::GetSingleton()->ReleaseSinks();
}

void ImeHost::Activate()
{
	const HWND hWnd = m_window.load();
	if (!hWnd) {
		return;
	}

	const DWORD gameThreadId = GetWindowThreadProcessId(m_gameWindow, nullptr);
	if (const HKL layout = GetKeyboardLayout(gameThreadId); layout) {
		ActivateKeyboardLayout(layout, KLF_ACTIVATE);
	}

	ImmAssociateContextEx(hWnd, nullptr, IACE_DEFAULT);
	SetImeOpen(true);

	m_active.store(true);
	auto* pIMEPanel = IMEPanel::GetSingleton();
	pIMEPanel->m_bEnabled.store(false);
	pIMEPanel->m_bDisableSpecialKey.store(false);
	ClearImePreview();
	SetFocus(hWnd);
	SetTimer(hWnd, kFocusTimer, 250, nullptr);
}

void ImeHost::Deactivate()
{
	const HWND hWnd = m_window.load();
	m_active.store(false);
	if (hWnd) {
		KillTimer(hWnd, kFocusTimer);
	}
	SetImeOpen(false);
	ClearImePreview();
	IMEPanel::GetSingleton()->ClearPendingCharacters();
	IMEPanel::GetSingleton()->m_bDisableSpecialKey.store(false);
	SetFocus(m_gameWindow);
}

void ImeHost::SetImeOpen(bool a_open)
{
	const HWND hWnd = m_window.load();
	if (!hWnd) {
		return;
	}

	HIMC hImc = ImmGetContext(hWnd);
	if (!hImc && a_open) {
		ImmAssociateContextEx(hWnd, nullptr, IACE_DEFAULT);
		hImc = ImmGetContext(hWnd);
	}
	if (hImc) {
		ImmSetOpenStatus(hImc, a_open ? TRUE : FALSE);
		ImmReleaseContext(hWnd, hImc);
	}
}

LRESULT CALLBACK ImeHost::WndProc(HWND a_hWnd, UINT a_uMsg, WPARAM a_wParam, LPARAM a_lParam)
{
	auto* self = ImeHost::GetSingleton();

	switch (a_uMsg) {
	case kActivateMessage:
		if (a_wParam) {
			self->Activate();
		} else {
			self->Deactivate();
		}
		return 0;

	case WM_IME_SETCONTEXT:
		return DefWindowProcW(a_hWnd, a_uMsg, a_wParam, NULL);

	case WM_IME_NOTIFY:
		if (!self->m_active.load()) {
			return 0;
		}
		switch (a_wParam) {
		case IMN_OPENCANDIDATE:
		case IMN_SETCANDIDATEPOS:
		case IMN_CHANGECANDIDATE:
			IMEPanel::GetSingleton()->m_bEnabled.store(true);
			Utils::UpdateCandidateList(a_hWnd);
			break;
		default:
			break;
		}
		return 0;

	case WM_IME_STARTCOMPOSITION:
		if (!self->m_active.load()) {
			return 0;
		}
		IMEPanel::GetSingleton()->m_bEnabled.store(true);
		IMEPanel::GetSingleton()->m_bDisableSpecialKey.store(true);
		return 0;

	case WM_IME_COMPOSITION:
		if (!self->m_active.load()) {
			return 0;
		}
		if (a_lParam & GCS_RESULTSTR) {
			const std::wstring result = Utils::ReadResultString(a_hWnd);
			for (const wchar_t ch : result) {
				IMEPanel::GetSingleton()->PushCharacter(ch);
			}
		}
		if (a_lParam & GCS_COMPSTR) {
			Utils::UpdateInputContent(a_hWnd);
		}
		return 0;

	case WM_IME_ENDCOMPOSITION:
		IMEPanel::GetSingleton()->m_bEnabled.store(false);
		ClearImePreview();
		SetTimer(a_hWnd, kSpecialKeyTimer, 150, nullptr);
		return 0;

	case WM_CHAR:
		if (self->m_active.load()) {
			IMEPanel::GetSingleton()->PushCharacter(static_cast<wchar_t>(a_wParam));
		}
		return 0;

	case WM_TIMER:
		if (a_wParam == kFocusTimer) {
			if (self->m_active.load() &&
				GetForegroundWindow() == self->m_gameWindow &&
				GetFocus() != a_hWnd) {
				SetFocus(a_hWnd);
			}
		} else if (a_wParam == kSpecialKeyTimer) {
			if (!IMEPanel::GetSingleton()->m_bEnabled.load()) {
				IMEPanel::GetSingleton()->m_bDisableSpecialKey.store(false);
			}
			KillTimer(a_hWnd, kSpecialKeyTimer);
		}
		return 0;

	default:
		break;
	}

	return DefWindowProcW(a_hWnd, a_uMsg, a_wParam, a_lParam);
}
