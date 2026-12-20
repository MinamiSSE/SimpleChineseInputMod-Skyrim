#include "PCH.h"

#include "Hooks/WindowsManager.h"

#include "detours/detours.h"

#include "Cirero.h"
#include "Hooks/InputManager.h"
#include "InputPanel.h"
#include "Utils.h"

namespace Hooks
{
	namespace
	{
		// The IME only supplies composition and candidate data. Its native windows are
		// suppressed and IMEPanel::OnRender draws the preview inside the game frame.
	}

	LRESULT WindowsManager::WndProcHook::thunk(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
	{
		if (!g_active.load()) {
			return func(hWnd, uMsg, wParam, lParam);
		}

		IMEPanel* pIMEPanel = IMEPanel::GetSingleton();
		RE::ControlMap* pControlMap = RE::ControlMap::GetSingleton();
		const bool nativeTextInput = pControlMap && pControlMap->textEntryCount != 0;

		switch (uMsg) {
		case WM_ACTIVATE:
			if (wParam == WA_ACTIVE) {
				DEBUG("[WinProc WM_ACTIVATE] Window Activated");
				pIMEPanel->csImeInformation.Enter();
				pIMEPanel->wstrComposition.clear();
				pIMEPanel->csImeInformation.Leave();
			}
			break;

		case WM_IME_NOTIFY:
			if (!nativeTextInput) {
				return func(hWnd, uMsg, wParam, lParam);
			}
			switch (wParam) {
			case IMN_OPENCANDIDATE:
			case IMN_SETCANDIDATEPOS:
			case IMN_CHANGECANDIDATE:
				{
					int token = rand();

					DEBUG("[WinProc IME_NOTIFY#{}] WPARAM: {:X}", token, wParam);
					pIMEPanel->m_bEnabled.store(true);
					Utils::UpdateCandidateList(hWnd);
				}
				break;
			default:
				break;
			}
			return S_OK;

		case WM_INPUTLANGCHANGE:
			DEBUG("[WinProc WM_INPUTLANGCHANGE]");
			Utils::UpdateInputMethodName((HKL)lParam);
			break;

		case WM_IME_STARTCOMPOSITION:
			if (!nativeTextInput) {
				return func(hWnd, uMsg, wParam, lParam);
			}
			DEBUG("[WinProc WM_IME_STARTCOMPOSITION]");
			pIMEPanel->m_bEnabled.store(true);
			pIMEPanel->m_bDisableSpecialKey.store(true);
			return S_OK;

		case WM_IME_COMPOSITION:
		{
			if (!nativeTextInput) {
				return func(hWnd, uMsg, wParam, lParam);
			}
			if (lParam & GCS_RESULTSTR) {
				DEBUG("[WinProc WM_IME_COMPOSITION] Updating Result String");
				Utils::GetResultString(hWnd);
			}
			if (lParam & GCS_COMPSTR) {
				DEBUG("[WinProc WM_IME_COMPOSITION] Updating Composition String");
				Utils::UpdateInputContent(hWnd);
			}
			return S_OK;
		}

		case WM_IME_ENDCOMPOSITION:
		{
			if (!nativeTextInput) {
				return func(hWnd, uMsg, wParam, lParam);
			}
			DEBUG("[WinProc WM_IME_ENDCOMPOSITION] Clearing candidate list and input content");
			pIMEPanel->m_bEnabled.store(false);

			pIMEPanel->csImeInformation.Enter();
			pIMEPanel->vwsCandidateList.clear();
			pIMEPanel->wstrComposition.clear();
			pIMEPanel->csImeInformation.Leave();

			auto f = [=](UINT32 time) -> bool {
				std::this_thread::sleep_for(std::chrono::milliseconds(time));
				if (!pIMEPanel->m_bEnabled.load()) {
					pIMEPanel->m_bDisableSpecialKey.store(false);
				}
				return true;
			};
			std::packaged_task<bool(UINT32)> task(f);
			std::future<bool> fut = task.get_future();
			std::thread task_td(std::move(task), 150);
			task_td.detach();
			return S_OK;
		}

		case WM_IME_SETSTATE:
			if (lParam == WIME_STATE_ENABLE) {
				DEBUG("[WinProc WM_IME_SETSTATE] Enable IME");
				ImmAssociateContextEx(hWnd, NULL, IACE_DEFAULT);
			} else {
				DEBUG("[WinProc WM_IME_SETSTATE] Disable IME");
				ImmAssociateContextEx(hWnd, NULL, NULL);
			}
			break;

		case WM_CHAR:
			if (!nativeTextInput) {
				return func(hWnd, uMsg, wParam, lParam);
			}
			DEBUG("[WinProc WM_CHAR] Param: 0x{:X}", wParam);
			Utils::SendUnicodeMessage(wParam);
			return S_OK;

		case WM_IME_SETCONTEXT:
			if (!nativeTextInput) {
				return func(hWnd, uMsg, wParam, lParam);
			}
			// Suppress all native IME windows; the preview is rendered inside the game.
			return DefWindowProcA(hWnd, WM_IME_SETCONTEXT, wParam, NULL);
		}
		return func(hWnd, uMsg, wParam, lParam);
	}

	void WindowsManager::Install(HWND hWnd)
	{
		// AE :$5F2AF0(36649)
		WndProcHook::func = reinterpret_cast<WNDPROC>(
			SetWindowLongPtrA(
				hWnd,
				GWLP_WNDPROC,
				reinterpret_cast<LONG_PTR>(WndProcHook::thunk)));
		if (!WndProcHook::func)
			ERROR("SetWindowLongPtrA failed!");
	}
}
